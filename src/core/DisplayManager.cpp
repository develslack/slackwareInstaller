#include "DisplayManager.h"

#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QRegularExpression>
#include <QScreen>
#include <QtGlobal>
#include <algorithm>
#include <fcntl.h>
#include <unistd.h>

namespace {

QByteArray readSysfsFileSafe(const QString& filePath) {
    const QByteArray encoded = QFile::encodeName(filePath);
    const int fd = ::open(encoded.constData(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) {
        return {};
    }

    char buffer[4096];
    const ssize_t bytesRead = ::read(fd, buffer, sizeof(buffer) - 1);
    ::close(fd);

    if (bytesRead <= 0) {
        return {};
    }
    buffer[bytesRead] = '\0';
    return QByteArray(buffer, static_cast<int>(bytesRead));
}

bool writeSysfsFileSafe(const QString& filePath, const QByteArray& data) {
    const QByteArray encoded = QFile::encodeName(filePath);
    const int fd = ::open(encoded.constData(), O_WRONLY | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) {
        return false;
    }

    const ssize_t written = ::write(fd, data.constData(), static_cast<size_t>(data.size()));
    ::close(fd);
    return written > 0;
}

void tryMaximizeFramebuffer(const QSize& targetSize) {
    if (!targetSize.isValid()) {
        return;
    }

    // 1. Buscar la cadena exacta de modo en /sys/class/graphics/fb0/modes (ej. "U:1920x1080p-60")
    const QByteArray rawModes = readSysfsFileSafe(QStringLiteral("/sys/class/graphics/fb0/modes"));
    const QString targetPrefix = QStringLiteral("%1x%2")
                                     .arg(targetSize.width())
                                     .arg(targetSize.height());

    if (!rawModes.isEmpty()) {
        const QStringList lines = QString::fromUtf8(rawModes).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        for (const QString& line : lines) {
            const QString trimmed = line.trimmed();
            if (trimmed.contains(targetPrefix)) {
                writeSysfsFileSafe(QStringLiteral("/sys/class/graphics/fb0/mode"),
                                   trimmed.toUtf8() + '\n');
                break;
            }
        }
    }

    // 2. Ajustar también virtual_size a la resolución máxima permitida
    const QByteArray virtSize = QByteArray::number(targetSize.width()) + "," +
                                QByteArray::number(targetSize.height()) + "\n";
    writeSysfsFileSafe(QStringLiteral("/sys/class/graphics/fb0/virtual_size"), virtSize);
}

} // namespace

QString DisplayInfo::summaryText() const {
    const QString cur = currentResolution.isValid()
                            ? QStringLiteral("%1x%2").arg(currentResolution.width()).arg(currentResolution.height())
                            : QStringLiteral("Desconocida");
    const QString minStr = minResolution.isValid()
                               ? QStringLiteral("%1x%2").arg(minResolution.width()).arg(minResolution.height())
                               : cur;
    const QString maxStr = maxResolution.isValid()
                               ? QStringLiteral("%1x%2").arg(maxResolution.width()).arg(maxResolution.height())
                               : cur;

    return QStringLiteral("Actual: %1 | Rango soportado: %2 a %3 (Escala: %4x)")
        .arg(cur, minStr, maxStr)
        .arg(scaleFactor, 0, 'f', 2);
}

DisplayInfo DisplayManager::prepareEnvironment(bool isFramebuffer) {
    QString connector;
    QList<QSize> modes = readKernelModes(&connector);
    QSize current = readCurrentFramebufferSize();

    const QSize maxMode = !modes.isEmpty() ? modes.last() : current;

    if (isFramebuffer && maxMode.isValid() && maxMode != current) {
        tryMaximizeFramebuffer(maxMode);
        const QSize updated = readCurrentFramebufferSize();
        if (updated.isValid()) {
            current = updated;
        } else {
            current = maxMode;
        }
    } else if (!current.isValid() && maxMode.isValid()) {
        current = maxMode;
    }

    if (isFramebuffer && current.isValid() && qEnvironmentVariableIsEmpty("QT_SCALE_FACTOR")) {
        const double scale = computeScaleFactor(current, nullptr);
        if (scale > 1.01) {
            qputenv("QT_SCALE_FACTOR", QByteArray::number(scale, 'f', 2));
        }
    }

    DisplayInfo info;
    info.connectorName = connector;
    info.supportedModes = modes;
    info.currentResolution = current;
    if (!modes.isEmpty()) {
        info.minResolution = modes.first();
        info.maxResolution = modes.last();
    } else {
        info.minResolution = current;
        info.maxResolution = current;
    }
    info.scaleFactor = computeScaleFactor(current, nullptr);
    info.tier = classifyTier(QSize(
        qRound(current.width() / info.scaleFactor),
        qRound(current.height() / info.scaleFactor)));

    return info;
}

DisplayInfo DisplayManager::detectDisplay(QScreen* screen) {
    if (!screen) {
        screen = QGuiApplication::primaryScreen();
    }

    QString connector;
    QList<QSize> modes = readKernelModes(&connector);

    QSize current = screen ? screen->geometry().size() : readCurrentFramebufferSize();
    if (current.isValid() && !modes.contains(current)) {
        modes.append(current);
        std::sort(modes.begin(), modes.end(), [](const QSize& a, const QSize& b) {
            const qint64 areaA = static_cast<qint64>(a.width()) * a.height();
            const qint64 areaB = static_cast<qint64>(b.width()) * b.height();
            if (areaA == areaB) {
                return a.width() < b.width();
            }
            return areaA < areaB;
        });
    }

    DisplayInfo info;
    info.connectorName = connector;
    info.supportedModes = modes;
    info.currentResolution = current;

    if (!modes.isEmpty()) {
        info.minResolution = modes.first();
        info.maxResolution = modes.last();
    } else {
        info.minResolution = current;
        info.maxResolution = current;
    }

    info.scaleFactor = computeScaleFactor(current, screen);
    info.tier = classifyTier(current);
    return info;
}

QList<QSize> DisplayManager::readKernelModes(QString* outConnector) {
    QList<QSize> modes;
    static const QRegularExpression modeRegex(QStringLiteral("(\\d{3,4})x(\\d{3,4})"));

    auto parseModesFile = [&](const QString& filePath) {
        const QByteArray raw = readSysfsFileSafe(filePath);
        if (raw.isEmpty()) {
            return;
        }
        const QStringList lines = QString::fromUtf8(raw).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        for (const QString& line : lines) {
            const QRegularExpressionMatch match = modeRegex.match(line.trimmed());
            if (match.hasMatch()) {
                const int w = match.captured(1).toInt();
                const int h = match.captured(2).toInt();
                if (w >= 640 && h >= 480) {
                    const QSize sz(w, h);
                    if (!modes.contains(sz)) {
                        modes.append(sz);
                    }
                }
            }
        }
    };

    // 1. Revisar conectores DRM activos (/sys/class/drm/card*-*/modes)
    QDir drmDir(QStringLiteral("/sys/class/drm"));
    const QStringList entries = drmDir.entryList({QStringLiteral("card*-*")}, QDir::Dirs);
    for (const QString& entry : entries) {
        const QString statusPath = drmDir.filePath(entry + QStringLiteral("/status"));
        const QString status = QString::fromUtf8(readSysfsFileSafe(statusPath)).trimmed();
        if (status == QStringLiteral("connected")) {
            if (outConnector && outConnector->isEmpty()) {
                *outConnector = entry;
            }
            parseModesFile(drmDir.filePath(entry + QStringLiteral("/modes")));
        }
    }

    // 2. Respaldo en framebuffer tradicional (/sys/class/graphics/fb0/modes)
    if (modes.isEmpty()) {
        parseModesFile(QStringLiteral("/sys/class/graphics/fb0/modes"));
        if (outConnector && outConnector->isEmpty() && QFile::exists(QStringLiteral("/dev/fb0"))) {
            *outConnector = QStringLiteral("fb0");
        }
    }

    std::sort(modes.begin(), modes.end(), [](const QSize& a, const QSize& b) {
        const qint64 areaA = static_cast<qint64>(a.width()) * a.height();
        const qint64 areaB = static_cast<qint64>(b.width()) * b.height();
        if (areaA == areaB) {
            return a.width() < b.width();
        }
        return areaA < areaB;
    });

    return modes;
}

QSize DisplayManager::readCurrentFramebufferSize() {
    const QByteArray raw = readSysfsFileSafe(QStringLiteral("/sys/class/graphics/fb0/virtual_size"));
    if (!raw.isEmpty()) {
        const QStringList parts = QString::fromUtf8(raw).trimmed().split(QLatin1Char(','));
        if (parts.size() == 2) {
            const int w = parts[0].toInt();
            const int h = parts[1].toInt();
            if (w > 0 && h > 0) {
                return QSize(w, h);
            }
        }
    }
    return {};
}

double DisplayManager::computeScaleFactor(const QSize& resolution, QScreen* screen) {
    if (!resolution.isValid()) {
        return 1.0;
    }

    if (screen) {
        const double dpi = screen->logicalDotsPerInch();
        if (dpi >= 168.0) {
            return 1.75;
        }
        if (dpi >= 135.0) {
            return 1.35;
        }
    }

    if (resolution.width() >= 3840 || resolution.height() >= 2160) {
        return 1.75;
    }
    if (resolution.width() >= 2560 || resolution.height() >= 1440) {
        return 1.35;
    }

    return 1.0;
}

ScreenTier DisplayManager::classifyTier(const QSize& effectiveResolution) {
    if (!effectiveResolution.isValid()) {
        return ScreenTier::Standard;
    }
    if (effectiveResolution.width() <= 1024 || effectiveResolution.height() <= 700) {
        return ScreenTier::Compact;
    }
    if (effectiveResolution.width() >= 2560 || effectiveResolution.height() >= 1440) {
        return ScreenTier::HiDPI;
    }
    return ScreenTier::Standard;
}
