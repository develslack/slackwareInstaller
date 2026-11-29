#include "NetworkModule.h"
#include "core/InstallContext.h"
#include "core/MirrorClient.h"

#include <QAbstractSocket>
#include <QComboBox>
#include <QFile>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHostAddress>
#include <QLabel>
#include <QLineEdit>
#include <QNetworkAddressEntry>
#include <QNetworkInterface>
#include <QProcess>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QSet>
#include <QVBoxLayout>
#include <unistd.h>

NetworkModule::NetworkModule(QWidget* parent)
    : QWidget(parent),
      m_mirrorClient(new MirrorClient(this)) {
    setupUi();

    connect(m_mirrorClient, &MirrorClient::downloadProgress,
            this, &NetworkModule::onDownloadProgress);
    connect(m_mirrorClient, &MirrorClient::indexReady,
            this, &NetworkModule::onIndexReady);
    connect(m_mirrorClient, &MirrorClient::indexError,
            this, &NetworkModule::onIndexError);
}

void NetworkModule::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(32, 28, 32, 24);
    mainLayout->setSpacing(18);

    auto* titleLabel = new QLabel(QStringLiteral("Configuración de Red y Repositorio"), this);
    titleLabel->setObjectName(QStringLiteral("pageTitle"));

    auto* subtitleLabel = new QLabel(
        QStringLiteral("Configure el acceso a Internet y sincronice el índice de paquetes "
                       "(PACKAGES.TXT) desde un servidor oficial de Slackware."),
        this);
    subtitleLabel->setObjectName(QStringLiteral("pageSubtitle"));
    subtitleLabel->setWordWrap(true);

    mainLayout->addWidget(titleLabel);
    mainLayout->addWidget(subtitleLabel);

    // =========================================================================
    // Tarjeta 1: Interfaz de red (DHCP / IP Estática)
    // =========================================================================
    auto* netCard = new QFrame(this);
    netCard->setObjectName(QStringLiteral("cardFrame"));
    auto* netLayout = new QGridLayout(netCard);
    netLayout->setContentsMargins(20, 16, 20, 16);
    netLayout->setHorizontalSpacing(14);
    netLayout->setVerticalSpacing(10);

    auto* netHeader = new QLabel(QStringLiteral("1. Adaptador de Red"), netCard);
    netHeader->setObjectName(QStringLiteral("sectionHeader"));
    netLayout->addWidget(netHeader, 0, 0, 1, 4);

    netLayout->addWidget(new QLabel(QStringLiteral("Interfaz:"), netCard), 1, 0);
    m_ifaceCombo = new QComboBox(netCard);
    m_refreshIfaceBtn = new QPushButton(QStringLiteral("Actualizar"), netCard);
    m_refreshIfaceBtn->setObjectName(QStringLiteral("secondaryButton"));

    netLayout->addWidget(m_ifaceCombo, 1, 1, 1, 2);
    netLayout->addWidget(m_refreshIfaceBtn, 1, 3);

    auto* modeRow = new QHBoxLayout();
    m_dhcpRadio = new QRadioButton(QStringLiteral("Automático (DHCP)"), netCard);
    m_staticRadio = new QRadioButton(QStringLiteral("IP Estática"), netCard);
    m_dhcpRadio->setChecked(true);
    modeRow->addWidget(m_dhcpRadio);
    modeRow->addSpacing(20);
    modeRow->addWidget(m_staticRadio);
    modeRow->addStretch();
    netLayout->addLayout(modeRow, 2, 1, 1, 3);

    netLayout->addWidget(new QLabel(QStringLiteral("Dirección IPv4:"), netCard), 3, 0);
    m_ipEdit = new QLineEdit(netCard);
    m_ipEdit->setPlaceholderText(QStringLiteral("Ej. 192.168.1.50"));
    netLayout->addWidget(m_ipEdit, 3, 1);

    netLayout->addWidget(new QLabel(QStringLiteral("Máscara / Prefijo:"), netCard), 3, 2);
    m_maskEdit = new QLineEdit(netCard);
    m_maskEdit->setPlaceholderText(QStringLiteral("Ej. 24 o 255.255.255.0"));
    m_maskEdit->setText(QStringLiteral("24"));
    netLayout->addWidget(m_maskEdit, 3, 3);

    netLayout->addWidget(new QLabel(QStringLiteral("Puerta de enlace:"), netCard), 4, 0);
    m_gwEdit = new QLineEdit(netCard);
    m_gwEdit->setPlaceholderText(QStringLiteral("Ej. 192.168.1.1"));
    netLayout->addWidget(m_gwEdit, 4, 1);

    netLayout->addWidget(new QLabel(QStringLiteral("Servidor DNS:"), netCard), 4, 2);
    m_dnsEdit = new QLineEdit(netCard);
    m_dnsEdit->setPlaceholderText(QStringLiteral("Ej. 1.1.1.1"));
    m_dnsEdit->setText(QStringLiteral("1.1.1.1"));
    netLayout->addWidget(m_dnsEdit, 4, 3);

    m_applyNetBtn = new QPushButton(QStringLiteral("Aplicar red"), netCard);
    m_applyNetBtn->setObjectName(QStringLiteral("secondaryButton"));
    m_netFeedbackLabel = new QLabel(QStringLiteral("Listo."), netCard);
    m_netFeedbackLabel->setWordWrap(true);

    netLayout->addWidget(m_applyNetBtn, 5, 0);
    netLayout->addWidget(m_netFeedbackLabel, 5, 1, 1, 3);

    netLayout->setColumnStretch(1, 1);
    netLayout->setColumnStretch(3, 1);
    mainLayout->addWidget(netCard);

    // =========================================================================
    // Tarjeta 2: Selección y sincronización de Mirror Slackware
    // =========================================================================
    auto* repoCard = new QFrame(this);
    repoCard->setObjectName(QStringLiteral("cardFrame"));
    auto* repoLayout = new QGridLayout(repoCard);
    repoLayout->setContentsMargins(20, 16, 20, 16);
    repoLayout->setHorizontalSpacing(14);
    repoLayout->setVerticalSpacing(10);

    auto* repoHeader = new QLabel(QStringLiteral("2. Mirror Oficial de Slackware"), repoCard);
    repoHeader->setObjectName(QStringLiteral("sectionHeader"));
    repoLayout->addWidget(repoHeader, 0, 0, 1, 3);

    repoLayout->addWidget(new QLabel(QStringLiteral("Rama / Arquitectura:"), repoCard), 1, 0);
    m_versionCombo = new QComboBox(repoCard);
    m_versionCombo->addItem(QStringLiteral("Slackware 15.0 (x86_64 Estable)"),
                            QStringLiteral("slackware64-15.0"));
    m_versionCombo->addItem(QStringLiteral("Slackware -current (x86_64 Rolling)"),
                            QStringLiteral("slackware64-current"));
    repoLayout->addWidget(m_versionCombo, 1, 1, 1, 2);

    repoLayout->addWidget(new QLabel(QStringLiteral("Servidor Mirror:"), repoCard), 2, 0);
    m_mirrorPresetCombo = new QComboBox(repoCard);
    m_mirrorPresetCombo->addItem(QStringLiteral("Oficial Principal (mirrors.slackware.com)"),
                                 QStringLiteral("https://mirrors.slackware.com/slackware/"));
    m_mirrorPresetCombo->addItem(QStringLiteral("Kernel.org CDN (mirrors.kernel.org)"),
                                 QStringLiteral("https://mirrors.kernel.org/slackware/"));
    m_mirrorPresetCombo->addItem(QStringLiteral("OSU Open Source Lab (ftp.osuosl.org)"),
                                 QStringLiteral("https://ftp.osuosl.org/pub/slackware/"));
    m_mirrorPresetCombo->addItem(QStringLiteral("URL personalizada..."),
                                 QString());
    repoLayout->addWidget(m_mirrorPresetCombo, 2, 1, 1, 2);

    repoLayout->addWidget(new QLabel(QStringLiteral("URL completa:"), repoCard), 3, 0);
    m_mirrorUrlEdit = new QLineEdit(repoCard);
    repoLayout->addWidget(m_mirrorUrlEdit, 3, 1, 1, 2);

    m_syncBtn = new QPushButton(QStringLiteral("Conectar y sincronizar catálogo"), repoCard);
    m_syncBtn->setObjectName(QStringLiteral("primaryButton"));

    m_syncProgress = new QProgressBar(repoCard);
    m_syncProgress->setRange(0, 100);
    m_syncProgress->setValue(0);
    m_syncProgress->setTextVisible(false);
    m_syncProgress->setFixedHeight(10);

    repoLayout->addWidget(m_syncBtn, 4, 0, 1, 2);
    repoLayout->addWidget(m_syncProgress, 4, 2);

    m_syncStatusLabel = new QLabel(
        QStringLiteral("Pulse «Conectar y sincronizar catálogo» para verificar el servidor."),
        repoCard);
    m_syncStatusLabel->setWordWrap(true);
    repoLayout->addWidget(m_syncStatusLabel, 5, 0, 1, 3);

    repoLayout->setColumnStretch(1, 1);
    repoLayout->setColumnStretch(2, 1);
    mainLayout->addWidget(repoCard);

    mainLayout->addStretch();

    connect(m_refreshIfaceBtn, &QPushButton::clicked, this, &NetworkModule::refreshInterfaces);
    connect(m_dhcpRadio, &QRadioButton::toggled, this, &NetworkModule::onIpModeToggled);
    connect(m_applyNetBtn, &QPushButton::clicked, this, &NetworkModule::onApplyNetworkClicked);
    connect(m_versionCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &NetworkModule::onVersionChanged);
    connect(m_mirrorPresetCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &NetworkModule::onMirrorPresetChanged);
    connect(m_mirrorUrlEdit, &QLineEdit::textChanged, this, [this]() {
        notifyStateChanged();
    });
    connect(m_syncBtn, &QPushButton::clicked, this, &NetworkModule::onSyncMirrorClicked);

    onIpModeToggled();
    updateMirrorUrlFromPreset();
}

void NetworkModule::onEnter(InstallContext* context) {
    m_context = context;
    refreshInterfaces();

    if (m_context) {
        if (!m_context->mirrorUrl.isEmpty()) {
            m_mirrorUrlEdit->setText(m_context->mirrorUrl);
        }
        if (m_cachedCatalog.isEmpty() && !m_context->packageCatalog.isEmpty()) {
            m_cachedCatalog = m_context->packageCatalog;
            m_syncedMirrorUrl = m_context->mirrorUrl;
        }
    }

    notifyStateChanged();
}

QString NetworkModule::normalizedMirrorUrl() const {
    QString url = m_mirrorUrlEdit->text().trimmed();
    if (!url.isEmpty() && !url.endsWith(QLatin1Char('/'))) {
        url.append(QLatin1Char('/'));
    }
    return url;
}

bool NetworkModule::isComplete() const {
    return !m_mirrorClient->isBusy() &&
           !m_cachedCatalog.isEmpty() &&
           !m_syncedMirrorUrl.isEmpty() &&
           m_syncedMirrorUrl == normalizedMirrorUrl();
}

void NetworkModule::refreshInterfaces() {
    const QString previous = m_ifaceCombo->currentData().toString();
    m_ifaceCombo->clear();

    QString activeSummary;
    for (const QNetworkInterface& iface : QNetworkInterface::allInterfaces()) {
        if (iface.flags().testFlag(QNetworkInterface::IsLoopBack)) {
            continue;
        }

        const bool isUp = iface.flags().testFlag(QNetworkInterface::IsUp);
        QString ipv4;
        for (const QNetworkAddressEntry& entry : iface.addressEntries()) {
            if (entry.ip().protocol() == QAbstractSocket::IPv4Protocol) {
                ipv4 = entry.ip().toString();
                break;
            }
        }

        const QString label = QStringLiteral("%1 — %2 %3")
                                  .arg(iface.name(),
                                       isUp ? QStringLiteral("ACTIVA") : QStringLiteral("INACTIVA"),
                                       ipv4.isEmpty() ? QStringLiteral("(sin IPv4)")
                                                      : QStringLiteral("[%1]").arg(ipv4));
        m_ifaceCombo->addItem(label, iface.name());

        if (isUp && !ipv4.isEmpty() && activeSummary.isEmpty()) {
            activeSummary = QStringLiteral("Conectado vía %1 (%2)").arg(iface.name(), ipv4);
        }
    }

    if (m_ifaceCombo->count() == 0) {
        m_ifaceCombo->addItem(QStringLiteral("No se detectaron adaptadores de red"), QString());
        m_netFeedbackLabel->setText(QStringLiteral("Sin tarjetas de red disponibles."));
        return;
    }

    const int prevIdx = m_ifaceCombo->findData(previous);
    if (prevIdx >= 0) {
        m_ifaceCombo->setCurrentIndex(prevIdx);
    }

    m_netFeedbackLabel->setText(activeSummary.isEmpty()
                                    ? QStringLiteral("Interfaz sin dirección IP asignada.")
                                    : activeSummary);
}

void NetworkModule::onIpModeToggled() {
    const bool manual = m_staticRadio->isChecked();
    m_ipEdit->setEnabled(manual);
    m_maskEdit->setEnabled(manual);
    m_gwEdit->setEnabled(manual);
    m_dnsEdit->setEnabled(manual);
}

void NetworkModule::onApplyNetworkClicked() {
    const QString iface = m_ifaceCombo->currentData().toString();
    if (iface.isEmpty()) {
        m_netFeedbackLabel->setText(QStringLiteral("Seleccione una interfaz de red válida."));
        return;
    }

    if (::geteuid() != 0) {
        m_netFeedbackLabel->setText(
            QStringLiteral("Modo vista previa (sin root): se mantiene la red activa del sistema."));
        refreshInterfaces();
        return;
    }

    m_applyNetBtn->setEnabled(false);

    if (m_dhcpRadio->isChecked()) {
        m_netFeedbackLabel->setText(QStringLiteral("Solicitando dirección IP por DHCP en %1...").arg(iface));
        QProcess::execute(QStringLiteral("ip"), {QStringLiteral("link"), QStringLiteral("set"), iface, QStringLiteral("up")});
        const int rc = QProcess::execute(QStringLiteral("dhcpcd"), {QStringLiteral("-n"), iface});
        m_netFeedbackLabel->setText(rc == 0
                                        ? QStringLiteral("DHCP configurado correctamente en %1.").arg(iface)
                                        : QStringLiteral("dhcpcd finalizó con código %1 en %2.").arg(rc).arg(iface));
    } else {
        const QString ip = m_ipEdit->text().trimmed();
        const QString mask = m_maskEdit->text().trimmed();
        const QString gw = m_gwEdit->text().trimmed();
        const QString dns = m_dnsEdit->text().trimmed();

        QHostAddress addrCheck;
        if (!addrCheck.setAddress(ip)) {
            m_netFeedbackLabel->setText(QStringLiteral("Dirección IPv4 inválida."));
            m_applyNetBtn->setEnabled(true);
            return;
        }

        QProcess::execute(QStringLiteral("ip"), {QStringLiteral("link"), QStringLiteral("set"), iface, QStringLiteral("up")});
        QProcess::execute(QStringLiteral("ip"), {QStringLiteral("addr"), QStringLiteral("flush"), QStringLiteral("dev"), iface});
        const int rcAddr = QProcess::execute(QStringLiteral("ip"),
                                             {QStringLiteral("addr"), QStringLiteral("add"),
                                              QStringLiteral("%1/%2").arg(ip, mask),
                                              QStringLiteral("dev"), iface});
        if (!gw.isEmpty()) {
            QProcess::execute(QStringLiteral("ip"), {QStringLiteral("route"), QStringLiteral("replace"), QStringLiteral("default"), QStringLiteral("via"), gw});
        }
        if (!dns.isEmpty()) {
            QFile resolv(QStringLiteral("/etc/resolv.conf"));
            if (resolv.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
                resolv.write(QStringLiteral("nameserver %1\n").arg(dns).toUtf8());
            }
        }

        m_netFeedbackLabel->setText(rcAddr == 0
                                        ? QStringLiteral("IP estática %1/%2 aplicada en %3.").arg(ip, mask, iface)
                                        : QStringLiteral("Error al aplicar dirección IP en %1.").arg(iface));
    }

    m_applyNetBtn->setEnabled(true);
    refreshInterfaces();
}

void NetworkModule::onVersionChanged(int index) {
    Q_UNUSED(index);
    updateMirrorUrlFromPreset();
}

void NetworkModule::onMirrorPresetChanged(int index) {
    Q_UNUSED(index);
    updateMirrorUrlFromPreset();
}

void NetworkModule::updateMirrorUrlFromPreset() {
    const QString base = m_mirrorPresetCombo->currentData().toString();
    const QString branch = m_versionCombo->currentData().toString();

    if (base.isEmpty()) {
        m_mirrorUrlEdit->setReadOnly(false);
        m_mirrorUrlEdit->setFocus();
    } else {
        m_mirrorUrlEdit->setReadOnly(false);
        m_mirrorUrlEdit->setText(base + branch + QLatin1Char('/'));
    }
    notifyStateChanged();
}

void NetworkModule::onSyncMirrorClicked() {
    const QString url = normalizedMirrorUrl();
    if (url.isEmpty()) {
        m_syncStatusLabel->setText(QStringLiteral("Ingrese la URL del mirror antes de conectar."));
        return;
    }

    m_syncBtn->setEnabled(false);
    m_syncProgress->setRange(0, 0);
    m_syncStatusLabel->setText(QStringLiteral("Descargando índice PACKAGES.TXT desde %1...").arg(url));
    m_mirrorClient->fetchPackageIndex(url);
    notifyStateChanged();
}

void NetworkModule::onDownloadProgress(qint64 received, qint64 total) {
    if (total > 0) {
        m_syncProgress->setRange(0, 100);
        m_syncProgress->setValue(static_cast<int>((received * 100) / total));
    }
}

void NetworkModule::onIndexReady(const QVector<SlackPackageInfo>& packages, qint64 elapsedMs) {
    m_syncBtn->setEnabled(true);
    m_syncProgress->setRange(0, 100);
    m_syncProgress->setValue(100);

    m_cachedCatalog = packages;
    m_syncedMirrorUrl = normalizedMirrorUrl();

    QSet<QString> uniqueSeries;
    for (const SlackPackageInfo& pkg : packages) {
        if (!pkg.series.isEmpty()) {
            uniqueSeries.insert(pkg.series);
        }
    }

    m_syncStatusLabel->setText(
        QStringLiteral("Conexión exitosa (%1 ms) — %2 paquetes indexados en %3 series oficiales.")
            .arg(elapsedMs)
            .arg(packages.size())
            .arg(uniqueSeries.size()));

    if (m_context) {
        m_context->mirrorUrl = m_syncedMirrorUrl;
        m_context->slackwareVersion = m_versionCombo->currentData().toString();
        m_context->packageCatalog = m_cachedCatalog;
    }

    notifyStateChanged();
}

void NetworkModule::onIndexError(const QString& errorMessage) {
    m_syncBtn->setEnabled(true);
    m_syncProgress->setRange(0, 100);
    m_syncProgress->setValue(0);
    m_syncStatusLabel->setText(errorMessage);
    notifyStateChanged();
}

bool NetworkModule::validate(InstallContext* context, QString* errorMessage) {
    if (!context) {
        return false;
    }

    const QString currentUrl = normalizedMirrorUrl();
    if (m_cachedCatalog.isEmpty() || m_syncedMirrorUrl != currentUrl) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Debe conectar y sincronizar PACKAGES.TXT con el servidor seleccionado antes de continuar.");
        }
        return false;
    }

    context->networkInterface = m_ifaceCombo->currentData().toString();
    context->useDhcp = m_dhcpRadio->isChecked();
    context->staticIp = m_ipEdit->text().trimmed();
    context->netmask = m_maskEdit->text().trimmed();
    context->gateway = m_gwEdit->text().trimmed();
    context->dns = m_dnsEdit->text().trimmed();
    context->slackwareVersion = m_versionCombo->currentData().toString();
    context->mirrorUrl = m_syncedMirrorUrl;
    context->packageCatalog = m_cachedCatalog;

    return true;
}
