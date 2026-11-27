#include "MirrorClient.h"

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QUrl>

MirrorClient::MirrorClient(QObject* parent)
    : QObject(parent),
      m_nam(new QNetworkAccessManager(this)) {}

MirrorClient::~MirrorClient() {
    cancel();
}

bool MirrorClient::isBusy() const {
    return m_activeReply != nullptr;
}

void MirrorClient::cancel() {
    if (m_activeReply) {
        m_activeReply->disconnect(this);
        m_activeReply->abort();
        m_activeReply->deleteLater();
        m_activeReply = nullptr;
    }
}

void MirrorClient::fetchPackageIndex(const QString& mirrorBaseUrl) {
    cancel();

    QString normalized = mirrorBaseUrl.trimmed();
    if (!normalized.endsWith(QLatin1Char('/'))) {
        normalized.append(QLatin1Char('/'));
    }

    const QUrl url(normalized + QStringLiteral("PACKAGES.TXT"));
    if (!url.isValid() || (url.scheme() != QStringLiteral("http") && url.scheme() != QStringLiteral("https"))) {
        emit indexError(QStringLiteral("La URL del repositorio debe comenzar con http:// o https://"));
        return;
    }

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QStringLiteral("SlackwareNetInstaller/" APP_VERSION));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);

    m_timer.start();
    m_activeReply = m_nam->get(request);

    connect(m_activeReply, &QNetworkReply::downloadProgress,
            this, &MirrorClient::downloadProgress);
    connect(m_activeReply, &QNetworkReply::finished,
            this, &MirrorClient::onReplyFinished);
}

void MirrorClient::onReplyFinished() {
    if (!m_activeReply) {
        return;
    }

    QNetworkReply* reply = m_activeReply;
    m_activeReply = nullptr;

    const qint64 elapsed = m_timer.elapsed();
    const QNetworkReply::NetworkError netErr = reply->error();
    const QString errString = reply->errorString();
    const QByteArray payload = reply->readAll();
    reply->deleteLater();

    if (netErr != QNetworkReply::NoError) {
        emit indexError(QStringLiteral("Error al descargar PACKAGES.TXT: %1").arg(errString));
        return;
    }

    const QVector<SlackPackageInfo> packages = parsePackagesTxt(payload);
    if (packages.isEmpty()) {
        emit indexError(QStringLiteral("El archivo PACKAGES.TXT descargado está vacío o no tiene formato válido de Slackware."));
        return;
    }

    emit indexReady(packages, elapsed);
}

QVector<SlackPackageInfo> MirrorClient::parsePackagesTxt(const QByteArray& rawData) {
    QVector<SlackPackageInfo> result;
    result.reserve(1600);

    static const QRegularExpression sizeRegex(QStringLiteral("(\\d+)"));

    const QString text = QString::fromUtf8(rawData);
    const QStringList lines = text.split(QLatin1Char('\n'));

    SlackPackageInfo current;
    bool inDescription = false;

    auto flushCurrent = [&]() {
        if (!current.fileName.isEmpty() && !current.location.isEmpty()) {
            // Extraer nombre base antes de versión-arquitectura-build (últimos 3 guiones)
            const QStringList dashParts = current.fileName.split(QLatin1Char('-'));
            if (dashParts.size() >= 4) {
                current.baseName = dashParts.mid(0, dashParts.size() - 3).join(QLatin1Char('-'));
            } else {
                current.baseName = current.fileName;
            }

            // Extraer serie desde "./slackware64/a" -> "a"
            const int lastSlash = current.location.lastIndexOf(QLatin1Char('/'));
            if (lastSlash != -1 && lastSlash + 1 < current.location.size()) {
                current.series = current.location.mid(lastSlash + 1).trimmed();
            }

            result.append(current);
        }
        current = SlackPackageInfo{};
        inDescription = false;
    };

    for (const QString& rawLine : lines) {
        const QString line = rawLine.trimmed();

        if (line.isEmpty()) {
            flushCurrent();
            continue;
        }

        if (line.startsWith(QStringLiteral("PACKAGE NAME:"))) {
            flushCurrent();
            current.fileName = line.mid(13).trimmed();
        } else if (line.startsWith(QStringLiteral("PACKAGE LOCATION:"))) {
            current.location = line.mid(17).trimmed();
        } else if (line.startsWith(QStringLiteral("PACKAGE SIZE (compressed):"))) {
            const auto m = sizeRegex.match(line.mid(26));
            if (m.hasMatch()) {
                current.compressedSizeKb = m.captured(1).toLongLong();
            }
        } else if (line.startsWith(QStringLiteral("PACKAGE SIZE (uncompressed):"))) {
            const auto m = sizeRegex.match(line.mid(28));
            if (m.hasMatch()) {
                current.uncompressedSizeKb = m.captured(1).toLongLong();
            }
        } else if (line.startsWith(QStringLiteral("PACKAGE DESCRIPTION:"))) {
            inDescription = true;
        } else if (inDescription && current.summary.isEmpty() && line.contains(QLatin1Char(':'))) {
            const int colonIdx = line.indexOf(QLatin1Char(':'));
            current.summary = line.mid(colonIdx + 1).trimmed();
        }
    }

    flushCurrent();
    return result;
}
