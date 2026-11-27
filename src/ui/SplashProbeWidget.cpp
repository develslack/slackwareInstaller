#include "SplashProbeWidget.h"
#include "core/DisplayManager.h"

#include <QDir>
#include <QFile>
#include <QFont>
#include <QGuiApplication>
#include <QLabel>
#include <QNetworkInterface>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QProgressBar>
#include <QScreen>
#include <QVBoxLayout>
#include <QtMath>
#include <unistd.h>

// ============================================================================
// Lienzo vectorial con animación fluida del emblema de Slackware
// ============================================================================
SplashLogoCanvas::SplashLogoCanvas(QWidget* parent)
    : QWidget(parent) {
    setMinimumSize(170, 170);
    setMaximumSize(220, 220);
}

void SplashLogoCanvas::setPhase(qreal angleDegrees, qreal pulseFactor) {
    m_angle = angleDegrees;
    m_pulse = pulseFactor;
    update();
}

void SplashLogoCanvas::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);

    const qreal side = qMin(width(), height());
    const QPointF center(width() / 2.0, height() / 2.0);
    const qreal baseRadius = side * 0.36;

    // 1. Halo exterior pulsante
    const qreal haloRadius = baseRadius + 10.0 + (m_pulse * 6.0);
    QRadialGradient haloGrad(center, haloRadius);
    haloGrad.setColorAt(0.55, QColor(56, 189, 248, 55));
    haloGrad.setColorAt(1.0, QColor(56, 189, 248, 0));
    p.setPen(Qt::NoPen);
    p.setBrush(haloGrad);
    p.drawEllipse(center, haloRadius, haloRadius);

    // 2. Anillo orbital giratorio (indicador continuo de actividad)
    const qreal ringRadius = baseRadius + 8.0;
    const QRectF ringRect(center.x() - ringRadius, center.y() - ringRadius,
                          ringRadius * 2.0, ringRadius * 2.0);

    QPen trackPen(QColor(51, 65, 85, 160), 3.5, Qt::SolidLine, Qt::RoundCap);
    p.setPen(trackPen);
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(ringRect);

    QPen arcPen(QColor(56, 189, 248), 4.0, Qt::SolidLine, Qt::RoundCap);
    p.setPen(arcPen);
    // Qt usa dieciseisavos de grado
    p.drawArc(ringRect, qRound(-m_angle * 16.0), 110 * 16);
    p.drawArc(ringRect, qRound((-m_angle + 180.0) * 16.0), 65 * 16);

    // 3. Medallón central azul profundo estilo Slackware
    QRadialGradient badgeGrad(center - QPointF(baseRadius * 0.25, baseRadius * 0.25),
                              baseRadius * 1.35);
    badgeGrad.setColorAt(0.0, QColor(30, 58, 138));
    badgeGrad.setColorAt(0.7, QColor(15, 23, 42));
    badgeGrad.setColorAt(1.0, QColor(9, 14, 26));

    p.setPen(QPen(QColor(96, 165, 250, 180), 2.0));
    p.setBrush(badgeGrad);
    p.drawEllipse(center, baseRadius, baseRadius);

    // Si existe un recurso gráfico personalizado en resources.qrc, usarlo dentro del medallón
    if (QFile::exists(QStringLiteral(":/icons/slackware-logo.png"))) {
        QPixmap logo(QStringLiteral(":/icons/slackware-logo.png"));
        const int iconSize = qRound(baseRadius * 1.35);
        const QPixmap scaled = logo.scaled(iconSize, iconSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        p.drawPixmap(qRound(center.x() - scaled.width() / 2.0),
                     qRound(center.y() - scaled.height() / 2.0),
                     scaled);
        return;
    }

    // 4. Emblema vectorial clásico: "S" estilizada + pipa minimalista de Slackware
    p.save();
    p.translate(center);
    const qreal scale = baseRadius / 56.0;
    p.scale(scale, scale);

    // Subrayado / pipa inferior característica
    QPainterPath pipePath;
    pipePath.moveTo(-26, 23);
    pipePath.lineTo(14, 23);
    pipePath.quadTo(24, 23, 27, 14);
    pipePath.lineTo(31, 16);
    pipePath.quadTo(26, 28, 13, 28);
    pipePath.lineTo(-26, 28);
    pipePath.closeSubpath();

    p.setPen(Qt::NoPen);
    p.setBrush(QColor(56, 189, 248));
    p.drawPath(pipePath);

    // Letra "S" central con leve balanceo
    const qreal sway = qSin(qDegreesToRadians(m_angle)) * 2.5;
    p.rotate(sway);

    QFont sFont = p.font();
    sFont.setBold(true);
    sFont.setItalic(true);
    sFont.setPixelSize(54);
    p.setFont(sFont);

    // Sombra sutil
    p.setPen(QColor(2, 6, 23, 180));
    p.drawText(QRectF(-30, -36, 62, 62), Qt::AlignCenter, QStringLiteral("S"));

    // Letra principal
    p.setPen(QColor(248, 250, 252));
    p.drawText(QRectF(-32, -38, 62, 62), Qt::AlignCenter, QStringLiteral("S"));
    p.restore();
}

// ============================================================================
// Widget contenedor de bienvenida y detección inicial
// ============================================================================
SplashProbeWidget::SplashProbeWidget(bool fullScreenMode, QWidget* parent)
    : QWidget(parent),
      m_fullScreen(fullScreenMode) {
    setupUi();

    // ~30 FPS: animación fluida incluso en framebuffer por software (linuxfb)
    m_animTimer.setInterval(33);
    connect(&m_animTimer, &QTimer::timeout, this, &SplashProbeWidget::onAnimationTick);
}

void SplashProbeWidget::setupUi() {
    setWindowTitle(QStringLiteral("Slackware Linux 15.0 — Inicializando"));
    setStyleSheet(QStringLiteral(R"(
        SplashProbeWidget {
            background-color: #0f172a;
        }
        #splashTitle {
            color: #f8fafc;
            font-size: 20px;
            font-weight: bold;
            letter-spacing: 2px;
            background: transparent;
        }
        #splashMessage {
            color: #e2e8f0;
            font-size: 15px;
            font-weight: 500;
            background: transparent;
        }
        #splashDetail {
            color: #38bdf8;
            font-size: 13px;
            font-weight: 600;
            background: transparent;
        }
        QProgressBar {
            background-color: #1e293b;
            border: 1px solid #334155;
            border-radius: 5px;
            height: 8px;
            text-align: center;
        }
        QProgressBar::chunk {
            background-color: #38bdf8;
            border-radius: 4px;
        }
    )"));

    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(48, 40, 48, 40);
    rootLayout->setSpacing(18);

    rootLayout->addStretch(2);

    m_logoCanvas = new SplashLogoCanvas(this);
    rootLayout->addWidget(m_logoCanvas, 0, Qt::AlignHCenter);

    auto* brandLabel = new QLabel(QStringLiteral("SLACKWARE LINUX 15.0"), this);
    brandLabel->setObjectName(QStringLiteral("splashTitle"));
    brandLabel->setAlignment(Qt::AlignCenter);
    rootLayout->addWidget(brandLabel);

    m_mainMessageLabel = new QLabel(
        QStringLiteral("Espere un segundo. Estamos preparando la resolución de su pantalla "
                       "y detectando dispositivos principales (mouse, teclado, red)"),
        this);
    m_mainMessageLabel->setObjectName(QStringLiteral("splashMessage"));
    m_mainMessageLabel->setAlignment(Qt::AlignCenter);
    m_mainMessageLabel->setWordWrap(true);
    m_mainMessageLabel->setMaximumWidth(680);
    rootLayout->addWidget(m_mainMessageLabel, 0, Qt::AlignHCenter);

    m_progressBar = new QProgressBar(this);
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(10);
    m_progressBar->setTextVisible(false);
    m_progressBar->setFixedWidth(360);
    rootLayout->addWidget(m_progressBar, 0, Qt::AlignHCenter);

    m_detailStatusLabel = new QLabel(QStringLiteral("Iniciando diagnóstico de hardware..."), this);
    m_detailStatusLabel->setObjectName(QStringLiteral("splashDetail"));
    m_detailStatusLabel->setAlignment(Qt::AlignCenter);
    rootLayout->addWidget(m_detailStatusLabel);

    rootLayout->addStretch(3);
}

void SplashProbeWidget::startProbing() {
    m_stage = 0;
    m_clock.start();
    m_animTimer.start();

    // Ejecutar las etapas secuencialmente sin congelar el repintado de la animación
    QTimer::singleShot(180, this, &SplashProbeWidget::runNextProbeStage);
}

void SplashProbeWidget::onAnimationTick() {
    const qint64 elapsedMs = m_clock.elapsed();
    const qreal angle = std::fmod(elapsedMs * 0.22, 360.0);
    const qreal pulse = (qSin(elapsedMs * 0.005) + 1.0) * 0.5;
    m_logoCanvas->setPhase(angle, pulse);
}

void SplashProbeWidget::runNextProbeStage() {
    switch (m_stage) {
    case 0:
        m_detailStatusLabel->setText(QStringLiteral("Detectando monitor y rango de resolución (mínima / máxima)..."));
        m_progressBar->setValue(35);
        probeDisplayStage();
        m_stage = 1;
        QTimer::singleShot(350, this, &SplashProbeWidget::runNextProbeStage);
        break;

    case 1:
        m_detailStatusLabel->setText(QStringLiteral("Verificando teclado y mouse (/dev/input)..."));
        m_progressBar->setValue(68);
        probeInputStage();
        m_stage = 2;
        QTimer::singleShot(350, this, &SplashProbeWidget::runNextProbeStage);
        break;

    case 2:
        m_detailStatusLabel->setText(QStringLiteral("Detectando tarjetas de red y unidades de disco..."));
        m_progressBar->setValue(95);
        probeStorageAndNetworkStage();
        m_stage = 3;
        QTimer::singleShot(420, this, &SplashProbeWidget::runNextProbeStage);
        break;

    default:
        m_progressBar->setValue(100);
        m_detailStatusLabel->setText(QStringLiteral("Hardware listo. Abriendo asistente de instalación..."));
        m_animTimer.stop();
        emit probeCompleted(m_context);
        break;
    }
}

void SplashProbeWidget::probeDisplayStage() {
    QScreen* screen = QGuiApplication::primaryScreen();
    const DisplayInfo info = DisplayManager::detectDisplay(screen);

    m_context.displayBackend = QGuiApplication::platformName();
    m_context.displayConnector = info.connectorName;
    m_context.displayScaleFactor = info.scaleFactor;

    if (info.currentResolution.isValid()) {
        m_context.screenResolution = QStringLiteral("%1x%2")
                                         .arg(info.currentResolution.width())
                                         .arg(info.currentResolution.height());
    }
    if (info.minResolution.isValid()) {
        m_context.minResolution = QStringLiteral("%1x%2")
                                      .arg(info.minResolution.width())
                                      .arg(info.minResolution.height());
    }
    if (info.maxResolution.isValid()) {
        m_context.maxResolution = QStringLiteral("%1x%2")
                                      .arg(info.maxResolution.width())
                                      .arg(info.maxResolution.height());
    }

    if (m_fullScreen && screen) {
        setGeometry(screen->geometry());
    }
}

void SplashProbeWidget::probeInputStage() {
    QDir inputDir(QStringLiteral("/dev/input"));
    const QStringList events = inputDir.entryList({QStringLiteral("event*")}, QDir::System);
    m_context.inputDevicesCount = events.size();
}

void SplashProbeWidget::probeStorageAndNetworkStage() {
    // Discos en /sys/block
    QStringList disks;
    QDir blockDir(QStringLiteral("/sys/block"));
    const QStringList blockEntries = blockDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString& dev : blockEntries) {
        if (dev.startsWith(QStringLiteral("loop")) ||
            dev.startsWith(QStringLiteral("ram")) ||
            dev.startsWith(QStringLiteral("zram")) ||
            dev.startsWith(QStringLiteral("sr"))) {
            continue;
        }
        disks << (QStringLiteral("/dev/") + dev);
    }
    m_context.detectedDisks = disks;

    // Interfaces de red
    QStringList netIfaces;
    for (const QNetworkInterface& iface : QNetworkInterface::allInterfaces()) {
        if (iface.flags().testFlag(QNetworkInterface::IsLoopBack)) {
            continue;
        }
        const bool isUp = iface.flags().testFlag(QNetworkInterface::IsUp);
        netIfaces << QStringLiteral("%1 (%2)")
                         .arg(iface.name(), isUp ? QStringLiteral("UP") : QStringLiteral("DOWN"));
    }
    m_context.detectedInterfaces = netIfaces;

    m_context.isUefi = QDir(QStringLiteral("/sys/firmware/efi")).exists();
    m_context.isRoot = (::geteuid() == 0);
}
