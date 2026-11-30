#include "ProfileModule.h"
#include "core/InstallContext.h"
#include "ui/ProfileIcons.h"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPushButton>
#include <QRadioButton>
#include <QStyle>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

// ============================================================================
// Tarjeta visual clicable con icono descriptivo por tipo de instalación
// ============================================================================
ProfileOptionCard::ProfileOptionCard(SystemProfile profile,
                                     const QString& title,
                                     const QString& subtitle,
                                     QWidget* parent)
    : QFrame(parent),
      m_profile(profile) {
    setObjectName(QStringLiteral("profileOptionCard"));
    setCursor(Qt::PointingHandCursor);
    setProperty("selected", false);

    auto* rootRow = new QHBoxLayout(this);
    rootRow->setContentsMargins(14, 12, 14, 12);
    rootRow->setSpacing(14);

    m_iconLabel = new QLabel(this);
    m_iconLabel->setFixedSize(52, 52);
    m_iconLabel->setAlignment(Qt::AlignCenter);
    m_iconLabel->setPixmap(ProfileIcons::pixmapForProfile(m_profile, 50, false));
    rootRow->addWidget(m_iconLabel, 0, Qt::AlignTop);

    auto* textCol = new QVBoxLayout();
    textCol->setSpacing(4);

    m_radio = new QRadioButton(title, this);
    m_radio->setStyleSheet(QStringLiteral("font-weight: bold; font-size: 14px; color: #0f172a;"));

    m_descLabel = new QLabel(subtitle, this);
    m_descLabel->setWordWrap(true);
    m_descLabel->setStyleSheet(QStringLiteral("color: #475569; font-size: 12px;"));

    textCol->addWidget(m_radio);
    textCol->addWidget(m_descLabel);
    rootRow->addLayout(textCol, 1);

    connect(m_radio, &QRadioButton::clicked, this, [this]() {
        emit cardClicked(m_profile);
    });
}

void ProfileOptionCard::setSelected(bool selected) {
    m_selected = selected;
    m_radio->blockSignals(true);
    m_radio->setChecked(selected);
    m_radio->blockSignals(false);

    m_iconLabel->setPixmap(ProfileIcons::pixmapForProfile(m_profile, 50, selected));
    setProperty("selected", selected);
    style()->unpolish(this);
    style()->polish(this);
}

void ProfileOptionCard::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        emit cardClicked(m_profile);
    }
    QFrame::mousePressEvent(event);
}

// ============================================================================
// Módulo principal de Perfiles y Paquetes
// ============================================================================
ProfileModule::ProfileModule(QWidget* parent)
    : QWidget(parent) {
    setupUi();
}

void ProfileModule::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(32, 24, 32, 20);
    mainLayout->setSpacing(16);

    auto* titleLabel = new QLabel(QStringLiteral("Perfil de Sistema y Selección de Paquetes"), this);
    titleLabel->setObjectName(QStringLiteral("pageTitle"));

    auto* subtitleLabel = new QLabel(
        QStringLiteral("Elija el tipo de instalación según el uso del equipo. El asistente seleccionará "
                       "automáticamente los entornos gráficos, servicios y paquetes necesarios."),
        this);
    subtitleLabel->setObjectName(QStringLiteral("pageSubtitle"));
    subtitleLabel->setWordWrap(true);

    mainLayout->addWidget(titleLabel);
    mainLayout->addWidget(subtitleLabel);

    // =========================================================================
    // Tarjeta 1: Cuadrícula 2x2 de perfiles con iconos descriptivos
    // =========================================================================
    auto* profileCard = new QFrame(this);
    profileCard->setObjectName(QStringLiteral("cardFrame"));
    profileCard->setStyleSheet(QStringLiteral(R"(
        #profileOptionCard {
            background-color: #f8fafc;
            border: 1px solid #cbd5e1;
            border-radius: 8px;
        }
        #profileOptionCard:hover {
            border-color: #60a5fa;
            background-color: #f1f5f9;
        }
        #profileOptionCard[selected="true"] {
            background-color: #eff6ff;
            border: 2px solid #2563eb;
        }
    )"));

    auto* profLayout = new QVBoxLayout(profileCard);
    profLayout->setContentsMargins(20, 16, 20, 16);
    profLayout->setSpacing(12);

    auto* profHeader = new QLabel(QStringLiteral("1. Tipo de Instalación"), profileCard);
    profHeader->setObjectName(QStringLiteral("sectionHeader"));
    profLayout->addWidget(profHeader);

    auto* cardsGrid = new QGridLayout();
    cardsGrid->setSpacing(12);

    auto* cardWorkstation = new ProfileOptionCard(
        SystemProfile::Workstation,
        QStringLiteral("1. Workstation"),
        QStringLiteral("Escritorio KDE Plasma por defecto, ofimática (Calligra), navegador web, audio y video."),
        profileCard);

    auto* cardServer = new ProfileOptionCard(
        SystemProfile::Server,
        QStringLiteral("2. Server"),
        QStringLiteral("Servicios y motores completos (Apache, MariaDB, PHP, Samba, SSH) + entorno ligero Blackbox."),
        profileCard);

    auto* cardPower = new ProfileOptionCard(
        SystemProfile::PowerStation,
        QStringLiteral("3. Power Station"),
        QStringLiteral("Múltiples escritorios (KDE, Xfce...) + todas las herramientas de desarrollo + todos los servidores."),
        profileCard);

    auto* cardFull = new ProfileOptionCard(
        SystemProfile::Full,
        QStringLiteral("4. Instalación Full"),
        QStringLiteral("Instala la totalidad de los paquetes y series oficiales de Slackware sin excepciones."),
        profileCard);

    m_profileCards.insert(SystemProfile::Workstation, cardWorkstation);
    m_profileCards.insert(SystemProfile::Server, cardServer);
    m_profileCards.insert(SystemProfile::PowerStation, cardPower);
    m_profileCards.insert(SystemProfile::Full, cardFull);

    cardsGrid->addWidget(cardWorkstation, 0, 0);
    cardsGrid->addWidget(cardServer, 0, 1);
    cardsGrid->addWidget(cardPower, 1, 0);
    cardsGrid->addWidget(cardFull, 1, 1);
    cardsGrid->setColumnStretch(0, 1);
    cardsGrid->setColumnStretch(1, 1);

    profLayout->addLayout(cardsGrid);

    m_profileDetailLabel = new QLabel(profileCard);
    m_profileDetailLabel->setWordWrap(true);
    m_profileDetailLabel->setStyleSheet(
        QStringLiteral("background-color: #f8fafc; border: 1px solid #e2e8f0; "
                       "border-radius: 6px; padding: 10px; color: #334155;"));
    profLayout->addWidget(m_profileDetailLabel);

    mainLayout->addWidget(profileCard);

    // =========================================================================
    // Tarjeta 2: Entornos gráficos y series opcionales
    // =========================================================================
    auto* deCard = new QFrame(this);
    deCard->setObjectName(QStringLiteral("cardFrame"));
    auto* deLayout = new QVBoxLayout(deCard);
    deLayout->setContentsMargins(20, 16, 20, 16);
    deLayout->setSpacing(10);

    auto* deHeader = new QLabel(QStringLiteral("2. Entornos de Escritorio y Componentes Opcionales"), deCard);
    deHeader->setObjectName(QStringLiteral("sectionHeader"));
    deLayout->addWidget(deHeader);

    m_desktopHintLabel = new QLabel(deCard);
    m_desktopHintLabel->setWordWrap(true);
    deLayout->addWidget(m_desktopHintLabel);

    auto* deGrid = new QGridLayout();
    deGrid->setHorizontalSpacing(20);
    deGrid->setVerticalSpacing(6);

    struct DesktopOpt {
        const char* id;
        const char* label;
    };
    const DesktopOpt desktops[] = {
        {"kde",         "KDE Plasma (Escritorio completo moderno)"},
        {"xfce",        "Xfce (Escritorio ligero y rápido)"},
        {"blackbox",    "Blackbox (Gestor de ventanas minimalista)"},
        {"fluxbox",     "Fluxbox (Gestor de ventanas ligero con pestañas)"},
        {"windowmaker", "Window Maker (Entorno clásico estilo NeXTSTEP)"}
    };

    int col = 0;
    int row = 0;
    for (const DesktopOpt& opt : desktops) {
        const QString id = QString::fromLatin1(opt.id);
        auto* cb = new QCheckBox(QString::fromUtf8(opt.label), deCard);
        m_desktopChecks.insert(id, cb);
        deGrid->addWidget(cb, row, col);
        col++;
        if (col >= 2) {
            col = 0;
            row++;
        }
        connect(cb, &QCheckBox::toggled, this, &ProfileModule::recalculateSelection);
    }
    deLayout->addLayout(deGrid);

    auto* extraLine = new QFrame(deCard);
    extraLine->setFrameShape(QFrame::HLine);
    extraLine->setStyleSheet(QStringLiteral("color: #e2e8f0;"));
    deLayout->addWidget(extraLine);

    auto* extraRow = new QHBoxLayout();
    extraRow->setSpacing(18);
    m_extraKernelSrcCheck = new QCheckBox(QStringLiteral("Código fuente Kernel (k)"), deCard);
    m_extraTexCheck = new QCheckBox(QStringLiteral("TeX / LaTeX (t)"), deCard);
    m_extraEmacsCheck = new QCheckBox(QStringLiteral("GNU Emacs (e)"), deCard);

    extraRow->addWidget(new QLabel(QStringLiteral("Series extra:"), deCard));
    extraRow->addWidget(m_extraKernelSrcCheck);
    extraRow->addWidget(m_extraTexCheck);
    extraRow->addWidget(m_extraEmacsCheck);
    extraRow->addStretch();
    deLayout->addLayout(extraRow);

    mainLayout->addWidget(deCard);

    // =========================================================================
    // Tarjeta 3: Resumen de descarga y verificación de espacio en disco
    // =========================================================================
    auto* statsCard = new QFrame(this);
    statsCard->setObjectName(QStringLiteral("cardFrame"));
    auto* statsLayout = new QHBoxLayout(statsCard);
    statsLayout->setContentsMargins(20, 14, 20, 14);
    statsLayout->setSpacing(16);

    auto* statsTextCol = new QVBoxLayout();
    m_statsLabel = new QLabel(QStringLiteral("Calculando paquetes..."), statsCard);
    m_statsLabel->setWordWrap(true);
    m_statsLabel->setStyleSheet(QStringLiteral("font-weight: 600; color: #0f172a;"));

    m_diskSpaceWarningLabel = new QLabel(statsCard);
    m_diskSpaceWarningLabel->setWordWrap(true);
    m_diskSpaceWarningLabel->setVisible(false);

    statsTextCol->addWidget(m_statsLabel);
    statsTextCol->addWidget(m_diskSpaceWarningLabel);

    m_inspectPackagesBtn = new QPushButton(QStringLiteral("Ver lista de paquetes..."), statsCard);
    m_inspectPackagesBtn->setObjectName(QStringLiteral("secondaryButton"));

    statsLayout->addLayout(statsTextCol, 1);
    statsLayout->addWidget(m_inspectPackagesBtn);

    mainLayout->addWidget(statsCard);
    mainLayout->addStretch();

    for (auto it = m_profileCards.begin(); it != m_profileCards.end(); ++it) {
        connect(it.value(), &ProfileOptionCard::cardClicked,
                this, &ProfileModule::onProfileSelected);
    }

    connect(m_extraKernelSrcCheck, &QCheckBox::toggled, this, &ProfileModule::recalculateSelection);
    connect(m_extraTexCheck, &QCheckBox::toggled, this, &ProfileModule::recalculateSelection);
    connect(m_extraEmacsCheck, &QCheckBox::toggled, this, &ProfileModule::recalculateSelection);
    connect(m_inspectPackagesBtn, &QPushButton::clicked, this, &ProfileModule::onInspectPackagesClicked);
}

void ProfileModule::onEnter(InstallContext* context) {
    m_context = context;

    if (m_context) {
        onProfileSelected(m_context->profile);
        if (!m_context->desktopEnvironments.isEmpty()) {
            for (auto it = m_desktopChecks.begin(); it != m_desktopChecks.end(); ++it) {
                it.value()->setChecked(m_context->desktopEnvironments.contains(it.key()));
            }
        }
    } else {
        onProfileSelected(SystemProfile::Workstation);
    }

    recalculateSelection();
}

void ProfileModule::onProfileSelected(SystemProfile profile) {
    m_selectedProfile = profile;

    for (auto it = m_profileCards.begin(); it != m_profileCards.end(); ++it) {
        it.value()->setSelected(it.key() == profile);
    }

    for (auto it = m_desktopChecks.begin(); it != m_desktopChecks.end(); ++it) {
        it.value()->blockSignals(true);
    }

    const bool isFull = (profile == SystemProfile::Full);
    m_extraKernelSrcCheck->setEnabled(!isFull);
    m_extraTexCheck->setEnabled(!isFull);
    m_extraEmacsCheck->setEnabled(!isFull);

    switch (profile) {
    case SystemProfile::Workstation:
        m_profileDetailLabel->setText(
            QStringLiteral("Detalle Workstation: Sistema base Slackware + Xorg + KDE Plasma por defecto + "
                           "Calligra (ofimática), Firefox/Thunderbird (navegación y correo), Audacious/MPlayer/Xine (audio y video), GIMP y visores PDF."));
        m_desktopHintLabel->setText(
            QStringLiteral("Workstation selecciona KDE por defecto (puede añadir escritorios adicionales si lo desea):"));
        for (auto it = m_desktopChecks.begin(); it != m_desktopChecks.end(); ++it) {
            it.value()->setEnabled(true);
            it.value()->setChecked(it.key() == QStringLiteral("kde"));
        }
        break;

    case SystemProfile::Server:
        m_profileDetailLabel->setText(
            QStringLiteral("Detalle Server: Todos los daemons y motores de servidor de Slackware (Apache httpd, MariaDB, PHP, "
                           "Samba, OpenSSH, BIND DNS, Postfix/Dovecot, vsftpd/ProFTPD, NetworkManager) + sesión gráfica ligera Blackbox."));
        m_desktopHintLabel->setText(
            QStringLiteral("Server incluye Blackbox por defecto para administración gráfica sin sobrecarga:"));
        for (auto it = m_desktopChecks.begin(); it != m_desktopChecks.end(); ++it) {
            it.value()->setEnabled(true);
            it.value()->setChecked(it.key() == QStringLiteral("blackbox"));
        }
        break;

    case SystemProfile::PowerStation:
        m_profileDetailLabel->setText(
            QStringLiteral("Detalle Power Station: Todo el stack de desarrollo (GCC, Clang/LLVM, CMake, Meson, Git, Python 3, Rust, GDB, "
                           "cabeceras del kernel) + todos los servicios de Server + suite completa de aplicaciones de escritorio."));
        m_desktopHintLabel->setText(
            QStringLiteral("Power Station permite seleccionar múltiples entornos gráficos simultáneamente:"));
        for (auto it = m_desktopChecks.begin(); it != m_desktopChecks.end(); ++it) {
            it.value()->setEnabled(true);
            it.value()->setChecked(it.key() == QStringLiteral("kde") || it.key() == QStringLiteral("xfce"));
        }
        break;

    case SystemProfile::Full:
        m_profileDetailLabel->setText(
            QStringLiteral("Detalle Instalación Full: El 100 % de los paquetes oficiales del repositorio seleccionado (todas las series: "
                           "a, ap, d, e, f, k, kde, l, n, t, tcl, x, xap, xfce, y)."));
        m_desktopHintLabel->setText(
            QStringLiteral("Instalación Full incluye automáticamente todos los entornos gráficos disponibles:"));
        for (auto it = m_desktopChecks.begin(); it != m_desktopChecks.end(); ++it) {
            it.value()->setChecked(true);
            it.value()->setEnabled(false);
        }
        m_extraKernelSrcCheck->setChecked(true);
        m_extraTexCheck->setChecked(true);
        m_extraEmacsCheck->setChecked(true);
        break;
    }

    for (auto it = m_desktopChecks.begin(); it != m_desktopChecks.end(); ++it) {
        it.value()->blockSignals(false);
    }

    recalculateSelection();
}

SystemProfile ProfileModule::currentSelectedProfile() const {
    return m_selectedProfile;
}

QStringList ProfileModule::selectedDesktops() const {
    QStringList list;
    for (auto it = m_desktopChecks.begin(); it != m_desktopChecks.end(); ++it) {
        if (it.value()->isChecked()) {
            list.append(it.key());
        }
    }
    return list;
}

QStringList ProfileModule::selectedExtraSeries() const {
    QStringList extras;
    if (m_extraKernelSrcCheck->isChecked()) {
        extras << QStringLiteral("k");
    }
    if (m_extraTexCheck->isChecked()) {
        extras << QStringLiteral("t");
    }
    if (m_extraEmacsCheck->isChecked()) {
        extras << QStringLiteral("e");
    }
    return extras;
}

qint64 ProfileModule::availableRootPartitionBytes() const {
    if (!m_context) {
        return 0;
    }
    for (const PlannedPartition& p : m_context->partitionPlan) {
        if (p.mountPoint == QStringLiteral("/") && p.action != QStringLiteral("delete")) {
            return p.sizeBytes;
        }
    }
    return 0;
}

void ProfileModule::recalculateSelection() {
    if (!m_context) {
        return;
    }

    const SystemProfile prof = currentSelectedProfile();
    const QStringList desktops = selectedDesktops();
    const QStringList extras = selectedExtraSeries();

    m_lastResolution = PackageEngine::resolve(m_context->packageCatalog, prof, desktops, extras);

    m_statsLabel->setText(
        QStringLiteral("Paquetes seleccionados: %1 | Descarga estimada: %2 | Espacio requerido en disco: %3\nSeries activas: %4")
            .arg(m_lastResolution.packages.size())
            .arg(PackageEngine::formatKbSize(m_lastResolution.compressedKb))
            .arg(PackageEngine::formatKbSize(m_lastResolution.uncompressedKb))
            .arg(m_lastResolution.activeSeries.join(QStringLiteral(", "))));

    const qint64 rootBytes = availableRootPartitionBytes();
    const qint64 requiredBytes = m_lastResolution.uncompressedKb * 1024LL;

    if (rootBytes > 0 && requiredBytes > (rootBytes - 512LL * 1024LL * 1024LL)) {
        m_diskSpaceWarningLabel->setText(
            QStringLiteral("ADVERTENCIA: El perfil requiere ~%1 descomprimidos y su partición '/' dispone de %2. "
                           "Reduzca paquetes o amplíe la partición raíz.")
                .arg(PackageEngine::formatKbSize(m_lastResolution.uncompressedKb))
                .arg(PackageEngine::formatKbSize(rootBytes / 1024LL)));
        m_diskSpaceWarningLabel->setStyleSheet(QStringLiteral("color: #b91c1c; font-weight: 600;"));
        m_diskSpaceWarningLabel->setVisible(true);
    } else if (desktops.isEmpty() && prof != SystemProfile::Full) {
        m_diskSpaceWarningLabel->setText(
            QStringLiteral("Seleccione al menos un entorno de escritorio para continuar."));
        m_diskSpaceWarningLabel->setStyleSheet(QStringLiteral("color: #b45309; font-weight: 600;"));
        m_diskSpaceWarningLabel->setVisible(true);
    } else {
        m_diskSpaceWarningLabel->setVisible(false);
    }

    notifyStateChanged();
}

void ProfileModule::onInspectPackagesClicked() {
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Detalle de Paquetes Seleccionados (%1)")
                           .arg(m_lastResolution.packages.size()));
    dlg.resize(780, 500);

    auto* layout = new QVBoxLayout(&dlg);
    auto* filterEdit = new QLineEdit(&dlg);
    filterEdit->setPlaceholderText(QStringLiteral("Filtrar por nombre o serie (ej. calligra, mariadb, kde, blackbox)..."));
    layout->addWidget(filterEdit);

    auto* table = new QTableWidget(m_lastResolution.packages.size(), 4, &dlg);
    table->setHorizontalHeaderLabels({
        QStringLiteral("Paquete"),
        QStringLiteral("Serie"),
        QStringLiteral("Descarga"),
        QStringLiteral("Descripción")
    });
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    table->verticalHeader()->setVisible(false);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    for (int i = 0; i < m_lastResolution.packages.size(); ++i) {
        const SlackPackageInfo& pkg = m_lastResolution.packages[i];
        table->setItem(i, 0, new QTableWidgetItem(pkg.baseName));
        table->setItem(i, 1, new QTableWidgetItem(pkg.series));
        table->setItem(i, 2, new QTableWidgetItem(PackageEngine::formatKbSize(pkg.compressedSizeKb)));
        table->setItem(i, 3, new QTableWidgetItem(pkg.summary));
    }

    connect(filterEdit, &QLineEdit::textChanged, &dlg, [table](const QString& text) {
        const QString needle = text.trimmed();
        for (int r = 0; r < table->rowCount(); ++r) {
            bool match = needle.isEmpty();
            if (!match) {
                for (int c = 0; c < table->columnCount(); ++c) {
                    if (table->item(r, c)->text().contains(needle, Qt::CaseInsensitive)) {
                        match = true;
                        break;
                    }
                }
            }
            table->setRowHidden(r, !match);
        }
    });

    layout->addWidget(table);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dlg);
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    layout->addWidget(buttons);

    dlg.exec();
}

bool ProfileModule::isComplete() const {
    if (m_lastResolution.packages.isEmpty()) {
        return false;
    }

    const SystemProfile prof = currentSelectedProfile();
    if (prof != SystemProfile::Full && selectedDesktops().isEmpty()) {
        return false;
    }

    const qint64 rootBytes = availableRootPartitionBytes();
    const qint64 requiredBytes = m_lastResolution.uncompressedKb * 1024LL;
    if (rootBytes > 0 && requiredBytes > (rootBytes - 512LL * 1024LL * 1024LL)) {
        return false;
    }

    return true;
}

bool ProfileModule::validate(InstallContext* context, QString* errorMessage) {
    if (!context) {
        return false;
    }

    const SystemProfile prof = currentSelectedProfile();
    const QStringList desktops = selectedDesktops();

    if (prof != SystemProfile::Full && desktops.isEmpty()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Seleccione al menos un entorno de escritorio.");
        }
        return false;
    }

    recalculateSelection();
    if (m_lastResolution.packages.isEmpty()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("No se encontraron paquetes válidos en el catálogo para el perfil elegido.");
        }
        return false;
    }

    const qint64 rootBytes = availableRootPartitionBytes();
    const qint64 requiredBytes = m_lastResolution.uncompressedKb * 1024LL;
    if (rootBytes > 0 && requiredBytes > (rootBytes - 512LL * 1024LL * 1024LL)) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Espacio insuficiente en la partición raíz '/' para instalar este perfil.");
        }
        return false;
    }

    context->profile = prof;
    context->desktopEnvironments = (prof == SystemProfile::Full)
                                       ? QStringList{QStringLiteral("kde"), QStringLiteral("xfce"), QStringLiteral("blackbox"), QStringLiteral("fluxbox"), QStringLiteral("windowmaker")}
                                       : desktops;
    context->selectedSeries = m_lastResolution.activeSeries;
    context->resolvedPackages = m_lastResolution.packages;
    context->totalDownloadKb = m_lastResolution.compressedKb;
    context->totalInstalledKb = m_lastResolution.uncompressedKb;

    return true;
}
