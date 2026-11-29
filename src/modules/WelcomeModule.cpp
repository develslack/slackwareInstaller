#include "WelcomeModule.h"
#include "core/DisplayManager.h"
#include "core/InstallContext.h"

#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QFrame>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QNetworkInterface>
#include <QScreen>
#include <QVBoxLayout>
#include <unistd.h>

WelcomeModule::WelcomeModule(QWidget* parent)
    : QWidget(parent) {
    setupUi();
}

void WelcomeModule::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(32, 28, 32, 24);
    mainLayout->setSpacing(20);

    auto* titleLabel = new QLabel(QStringLiteral("Bienvenido a Slackware Linux 15.0"), this);
    titleLabel->setObjectName(QStringLiteral("pageTitle"));

    auto* subtitleLabel = new QLabel(
        QStringLiteral("Este asistente configurará su equipo e instalará Slackware directamente "
                       "desde los repositorios oficiales en red según el perfil de sistema elegido."),
        this);
    subtitleLabel->setObjectName(QStringLiteral("pageSubtitle"));
    subtitleLabel->setWordWrap(true);

    mainLayout->addWidget(titleLabel);
    mainLayout->addWidget(subtitleLabel);

    // Tarjeta 1: Idioma y distribución de teclado
    auto* localeCard = new QFrame(this);
    localeCard->setObjectName(QStringLiteral("cardFrame"));
    auto* localeLayout = new QGridLayout(localeCard);
    localeLayout->setContentsMargins(20, 18, 20, 18);
    localeLayout->setHorizontalSpacing(16);
    localeLayout->setVerticalSpacing(12);

    auto* localeHeader = new QLabel(QStringLiteral("Idioma y Teclado"), localeCard);
    localeHeader->setObjectName(QStringLiteral("sectionHeader"));
    localeLayout->addWidget(localeHeader, 0, 0, 1, 2);

    localeLayout->addWidget(new QLabel(QStringLiteral("Idioma del asistente:"), localeCard), 1, 0);
    m_languageCombo = new QComboBox(localeCard);
    m_languageCombo->addItem(QStringLiteral("Español (España / Latinoamérica)"), QStringLiteral("es_ES"));
    m_languageCombo->addItem(QStringLiteral("English (United States)"), QStringLiteral("en_US"));
    localeLayout->addWidget(m_languageCombo, 1, 1);

    localeLayout->addWidget(new QLabel(QStringLiteral("Distribución de teclado:"), localeCard), 2, 0);
    m_keymapCombo = new QComboBox(localeCard);
    m_keymapCombo->addItem(QStringLiteral("Español (es)"), QStringLiteral("es"));
    m_keymapCombo->addItem(QStringLiteral("Latinoamericano (la-latin1)"), QStringLiteral("la-latin1"));
    m_keymapCombo->addItem(QStringLiteral("Inglés US (us)"), QStringLiteral("us"));
    localeLayout->addWidget(m_keymapCombo, 2, 1);

    localeLayout->setColumnStretch(1, 1);
    mainLayout->addWidget(localeCard);

    // Tarjeta 2: Diagnóstico de hardware levantado por el kernel
    auto* hwCard = new QFrame(this);
    hwCard->setObjectName(QStringLiteral("cardFrame"));
    auto* hwLayout = new QGridLayout(hwCard);
    hwLayout->setContentsMargins(20, 18, 20, 18);
    hwLayout->setHorizontalSpacing(16);
    hwLayout->setVerticalSpacing(10);

    auto* hwHeader = new QLabel(QStringLiteral("Hardware detectado por el Kernel"), hwCard);
    hwHeader->setObjectName(QStringLiteral("sectionHeader"));
    hwLayout->addWidget(hwHeader, 0, 0, 1, 2);

    m_videoStatusLabel = new QLabel(QStringLiteral("Detectando..."), hwCard);
    m_inputStatusLabel = new QLabel(QStringLiteral("Detectando..."), hwCard);
    m_diskStatusLabel = new QLabel(QStringLiteral("Detectando..."), hwCard);
    m_netStatusLabel = new QLabel(QStringLiteral("Detectando..."), hwCard);
    m_firmwareStatusLabel = new QLabel(QStringLiteral("Detectando..."), hwCard);

    m_videoStatusLabel->setWordWrap(true);
    m_diskStatusLabel->setWordWrap(true);
    m_netStatusLabel->setWordWrap(true);

    hwLayout->addWidget(new QLabel(QStringLiteral("1. Video y Pantalla:"), hwCard), 1, 0);
    hwLayout->addWidget(m_videoStatusLabel, 1, 1);

    hwLayout->addWidget(new QLabel(QStringLiteral("2. Teclado y Ratón:"), hwCard), 2, 0);
    hwLayout->addWidget(m_inputStatusLabel, 2, 1);

    hwLayout->addWidget(new QLabel(QStringLiteral("3. Discos disponibles:"), hwCard), 3, 0);
    hwLayout->addWidget(m_diskStatusLabel, 3, 1);

    hwLayout->addWidget(new QLabel(QStringLiteral("4. Interfaces de red:"), hwCard), 4, 0);
    hwLayout->addWidget(m_netStatusLabel, 4, 1);

    hwLayout->addWidget(new QLabel(QStringLiteral("5. Modo de arranque:"), hwCard), 5, 0);
    hwLayout->addWidget(m_firmwareStatusLabel, 5, 1);

    hwLayout->setColumnStretch(1, 1);
    mainLayout->addWidget(hwCard);

    mainLayout->addStretch();

    connect(m_languageCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) { notifyStateChanged(); });
    connect(m_keymapCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) { notifyStateChanged(); });
}

void WelcomeModule::onEnter(InstallContext* context) {
    probeInitialHardware(context);
}

bool WelcomeModule::isComplete() const {
    return m_hasDetectedDisks &&
           m_languageCombo && !m_languageCombo->currentData().toString().isEmpty() &&
           m_keymapCombo && !m_keymapCombo->currentData().toString().isEmpty();
}

void WelcomeModule::probeInitialHardware(InstallContext* context) {
    const QString platform = QGuiApplication::platformName();
    const DisplayInfo disp = DisplayManager::detectDisplay(QGuiApplication::primaryScreen());
    const bool hasFb = QFile::exists(QStringLiteral("/dev/fb0"));
    const bool hasDrm = !disp.connectorName.isEmpty() || QFile::exists(QStringLiteral("/dev/dri/card0"));

    const QString videoSummary = QStringLiteral("Backend: %1 | %2 | fb0: %3 | DRM: %4")
                                     .arg(platform,
                                          disp.summaryText(),
                                          hasFb ? QStringLiteral("OK") : QStringLiteral("No"),
                                          hasDrm ? QStringLiteral("OK") : QStringLiteral("No"));
    m_videoStatusLabel->setText(videoSummary);

    QDir inputDir(QStringLiteral("/dev/input"));
    const QStringList events = inputDir.entryList({QStringLiteral("event*")}, QDir::System);
    m_inputStatusLabel->setText(
        QStringLiteral("%1 dispositivo(s) evdev activos").arg(events.size()));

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
    m_hasDetectedDisks = !disks.isEmpty();
    m_diskStatusLabel->setText(disks.isEmpty()
                                   ? QStringLiteral("Ningún disco detectado")
                                   : disks.join(QStringLiteral(", ")));

    QStringList netIfaces;
    for (const QNetworkInterface& iface : QNetworkInterface::allInterfaces()) {
        if (iface.flags().testFlag(QNetworkInterface::IsLoopBack)) {
            continue;
        }
        const bool isUp = iface.flags().testFlag(QNetworkInterface::IsUp);
        netIfaces << QStringLiteral("%1 (%2)").arg(iface.name(), isUp ? QStringLiteral("UP") : QStringLiteral("DOWN"));
    }
    m_netStatusLabel->setText(netIfaces.isEmpty()
                                  ? QStringLiteral("Sin tarjetas de red detectadas")
                                  : netIfaces.join(QStringLiteral(", ")));

    const bool isUefi = QDir(QStringLiteral("/sys/firmware/efi")).exists();
    const bool isRoot = (::geteuid() == 0);
    m_firmwareStatusLabel->setText(
        QStringLiteral("%1 | Permisos: %2")
            .arg(isUefi ? QStringLiteral("UEFI") : QStringLiteral("BIOS Legacy"),
                 isRoot ? QStringLiteral("root (listo para instalar)")
                        : QStringLiteral("usuario normal (modo vista previa)")));

    if (context) {
        context->isUefi = isUefi;
        context->isRoot = isRoot;
        context->displayBackend = platform;
        context->displayConnector = disp.connectorName;
        context->displayScaleFactor = disp.scaleFactor;
        if (disp.currentResolution.isValid()) {
            context->screenResolution = QStringLiteral("%1x%2")
                                            .arg(disp.currentResolution.width())
                                            .arg(disp.currentResolution.height());
        }
        if (disp.minResolution.isValid()) {
            context->minResolution = QStringLiteral("%1x%2")
                                         .arg(disp.minResolution.width())
                                         .arg(disp.minResolution.height());
        }
        if (disp.maxResolution.isValid()) {
            context->maxResolution = QStringLiteral("%1x%2")
                                         .arg(disp.maxResolution.width())
                                         .arg(disp.maxResolution.height());
        }
        context->inputDevicesCount = events.size();
        context->detectedDisks = disks;
        context->detectedInterfaces = netIfaces;
    }

    notifyStateChanged();
}

bool WelcomeModule::validate(InstallContext* context, QString* errorMessage) {
    if (!context) {
        return false;
    }

    context->language = m_languageCombo->currentData().toString();
    context->keymap = m_keymapCombo->currentData().toString();

    if (context->detectedDisks.isEmpty()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("No se detectaron unidades de almacenamiento en /sys/block para instalar el sistema.");
        }
        return false;
    }

    return true;
}
