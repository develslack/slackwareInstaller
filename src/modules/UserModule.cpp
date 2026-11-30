#include "UserModule.h"
#include "core/InstallContext.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QVBoxLayout>

namespace {

constexpr int kMinPasswordLength = 6;

struct GroupDefinition {
    const char* name;
    const char* description;
    bool defaultChecked;
};

const GroupDefinition kSlackwareGroups[] = {
    {"wheel",   "Administración del sistema y acceso a sudo", true},
    {"audio",   "Dispositivos de sonido (ALSA / PipeWire)",   true},
    {"video",   "Aceleración gráfica 3D y cámaras (DRM)",     true},
    {"netdev",  "Gestión de interfaces de red (NetworkManager)", true},
    {"plugdev", "Montaje automático de USB y discos extraíbles", true},
    {"power",   "Suspensión, hibernación y apagado",          true},
    {"cdrom",   "Unidades ópticas CD/DVD",                    true},
    {"scanner", "Escáneres e imagen (SANE)",                  true},
    {"lp",      "Impresoras y cola de impresión (CUPS)",      true}
};

QString desktopDisplayLabel(const QString& id) {
    if (id == QStringLiteral("kde")) {
        return QStringLiteral("KDE Plasma (xinitrc.plasma)");
    }
    if (id == QStringLiteral("xfce")) {
        return QStringLiteral("Xfce (xinitrc.xfce)");
    }
    if (id == QStringLiteral("blackbox")) {
        return QStringLiteral("Blackbox (xinitrc.blackbox)");
    }
    if (id == QStringLiteral("fluxbox")) {
        return QStringLiteral("Fluxbox (xinitrc.fluxbox)");
    }
    if (id == QStringLiteral("windowmaker")) {
        return QStringLiteral("Window Maker (xinitrc.wmaker)");
    }
    return id;
}

} // namespace

UserModule::UserModule(QWidget* parent)
    : QWidget(parent) {
    setupUi();
}

void UserModule::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(32, 24, 32, 20);
    mainLayout->setSpacing(16);

    auto* titleLabel = new QLabel(QStringLiteral("Cuentas de Usuario, Entorno y Seguridad"), this);
    titleLabel->setObjectName(QStringLiteral("pageTitle"));

    auto* subtitleLabel = new QLabel(
        QStringLiteral("Defina la contraseña del administrador (root), cree su cuenta de usuario, "
                       "elija su intérprete de comandos (shell), el entorno gráfico predeterminado y los grupos del sistema."),
        this);
    subtitleLabel->setObjectName(QStringLiteral("pageSubtitle"));
    subtitleLabel->setWordWrap(true);

    mainLayout->addWidget(titleLabel);
    mainLayout->addWidget(subtitleLabel);

    // =========================================================================
    // Tarjeta 1: Equipo y contraseña de administrador (root)
    // =========================================================================
    auto* rootCard = new QFrame(this);
    rootCard->setObjectName(QStringLiteral("cardFrame"));
    auto* rootLayout = new QGridLayout(rootCard);
    rootLayout->setContentsMargins(20, 14, 20, 14);
    rootLayout->setHorizontalSpacing(14);
    rootLayout->setVerticalSpacing(10);

    auto* rootHeader = new QLabel(QStringLiteral("1. Equipo y Administrador (root)"), rootCard);
    rootHeader->setObjectName(QStringLiteral("sectionHeader"));
    rootLayout->addWidget(rootHeader, 0, 0, 1, 4);

    rootLayout->addWidget(new QLabel(QStringLiteral("Nombre del equipo (Hostname):"), rootCard), 1, 0);
    m_hostnameEdit = new QLineEdit(rootCard);
    m_hostnameEdit->setPlaceholderText(QStringLiteral("Ej. slackbox"));
    m_hostnameEdit->setText(QStringLiteral("slackbox"));
    rootLayout->addWidget(m_hostnameEdit, 1, 1);

    rootLayout->addWidget(new QLabel(QStringLiteral("Zona horaria:"), rootCard), 1, 2);
    m_timezoneCombo = new QComboBox(rootCard);
    m_timezoneCombo->setEditable(true);
    m_timezoneCombo->addItems({
        QStringLiteral("America/Argentina/Buenos_Aires"),
        QStringLiteral("America/Mexico_City"),
        QStringLiteral("America/Bogota"),
        QStringLiteral("America/Santiago"),
        QStringLiteral("America/Lima"),
        QStringLiteral("America/Montevideo"),
        QStringLiteral("Europe/Madrid"),
        QStringLiteral("UTC")
    });
    rootLayout->addWidget(m_timezoneCombo, 1, 3);

    rootLayout->addWidget(new QLabel(QStringLiteral("Contraseña de root:"), rootCard), 2, 0);
    m_rootPassEdit = new QLineEdit(rootCard);
    m_rootPassEdit->setEchoMode(QLineEdit::Password);
    m_rootPassEdit->setPlaceholderText(QStringLiteral("Mínimo 6 caracteres"));
    rootLayout->addWidget(m_rootPassEdit, 2, 1);

    rootLayout->addWidget(new QLabel(QStringLiteral("Confirmar root:"), rootCard), 2, 2);
    m_rootPassConfirmEdit = new QLineEdit(rootCard);
    m_rootPassConfirmEdit->setEchoMode(QLineEdit::Password);
    m_rootPassConfirmEdit->setPlaceholderText(QStringLiteral("Repita la contraseña"));
    rootLayout->addWidget(m_rootPassConfirmEdit, 2, 3);

    m_showRootPassCheck = new QCheckBox(QStringLiteral("Mostrar contraseñas de root"), rootCard);
    m_rootStatusLabel = new QLabel(QStringLiteral("Ingrese y confirme la contraseña de root."), rootCard);
    m_rootStatusLabel->setWordWrap(true);

    rootLayout->addWidget(m_showRootPassCheck, 3, 0, 1, 2);
    rootLayout->addWidget(m_rootStatusLabel, 3, 2, 1, 2);

    rootLayout->setColumnStretch(1, 1);
    rootLayout->setColumnStretch(3, 1);
    mainLayout->addWidget(rootCard);

    // =========================================================================
    // Tarjeta 2: Creación de usuario normal, Shell, Entorno Gráfico y sudo
    // =========================================================================
    auto* userCard = new QFrame(this);
    userCard->setObjectName(QStringLiteral("cardFrame"));
    auto* userLayout = new QGridLayout(userCard);
    userLayout->setContentsMargins(20, 14, 20, 14);
    userLayout->setHorizontalSpacing(14);
    userLayout->setVerticalSpacing(10);

    auto* userHeader = new QLabel(QStringLiteral("2. Cuenta de Usuario Habitual y Sesión"), userCard);
    userHeader->setObjectName(QStringLiteral("sectionHeader"));
    userLayout->addWidget(userHeader, 0, 0, 1, 4);

    userLayout->addWidget(new QLabel(QStringLiteral("Usuario (login):"), userCard), 1, 0);
    m_usernameEdit = new QLineEdit(userCard);
    m_usernameEdit->setPlaceholderText(QStringLiteral("En minúsculas, ej. augusto"));
    userLayout->addWidget(m_usernameEdit, 1, 1);

    userLayout->addWidget(new QLabel(QStringLiteral("Nombre completo:"), userCard), 1, 2);
    m_fullNameEdit = new QLineEdit(userCard);
    m_fullNameEdit->setPlaceholderText(QStringLiteral("Opcional, ej. Augusto"));
    userLayout->addWidget(m_fullNameEdit, 1, 3);

    userLayout->addWidget(new QLabel(QStringLiteral("Contraseña de usuario:"), userCard), 2, 0);
    m_userPassEdit = new QLineEdit(userCard);
    m_userPassEdit->setEchoMode(QLineEdit::Password);
    m_userPassEdit->setPlaceholderText(QStringLiteral("Mínimo 6 caracteres"));
    userLayout->addWidget(m_userPassEdit, 2, 1);

    userLayout->addWidget(new QLabel(QStringLiteral("Confirmar contraseña:"), userCard), 2, 2);
    m_userPassConfirmEdit = new QLineEdit(userCard);
    m_userPassConfirmEdit->setEchoMode(QLineEdit::Password);
    m_userPassConfirmEdit->setPlaceholderText(QStringLiteral("Repita la contraseña"));
    userLayout->addWidget(m_userPassConfirmEdit, 2, 3);

    // Fila 3: Shell de usuario y Entorno gráfico predeterminado
    userLayout->addWidget(new QLabel(QStringLiteral("Shell predeterminado:"), userCard), 3, 0);
    m_shellCombo = new QComboBox(userCard);
    m_shellCombo->addItem(QStringLiteral("Bash (/bin/bash — Estándar GNU/Linux)"), QStringLiteral("/bin/bash"));
    m_shellCombo->addItem(QStringLiteral("C Shell (/bin/csh — tcsh)"), QStringLiteral("/bin/csh"));
    m_shellCombo->addItem(QStringLiteral("Z Shell (/bin/zsh)"), QStringLiteral("/bin/zsh"));
    userLayout->addWidget(m_shellCombo, 3, 1);

    userLayout->addWidget(new QLabel(QStringLiteral("Entorno gráfico inicial:"), userCard), 3, 2);
    m_desktopCombo = new QComboBox(userCard);
    populateDesktopOptions({});
    userLayout->addWidget(m_desktopCombo, 3, 3);

    // Fila 4: Mostrar contraseña + Estado de validación
    m_showUserPassCheck = new QCheckBox(QStringLiteral("Mostrar contraseñas de usuario"), userCard);
    m_userStatusLabel = new QLabel(QStringLiteral("Complete el nombre de usuario y su contraseña."), userCard);
    m_userStatusLabel->setWordWrap(true);

    userLayout->addWidget(m_showUserPassCheck, 4, 0, 1, 2);
    userLayout->addWidget(m_userStatusLabel, 4, 2, 1, 2);

    // Fila 5: Modo de arranque gráfico (runlevel 4) y privilegios sudo
    m_graphicalLoginCheck = new QCheckBox(
        QStringLiteral("Iniciar directamente en modo gráfico (runlevel 4 / gestor de sesiones X11)"),
        userCard);
    m_graphicalLoginCheck->setChecked(true);
    userLayout->addWidget(m_graphicalLoginCheck, 5, 0, 1, 4);

    m_sudoCheck = new QCheckBox(
        QStringLiteral("Habilitar privilegios de administrador con sudo (configura el grupo 'wheel' en /etc/sudoers.d/)"),
        userCard);
    m_sudoCheck->setChecked(true);
    userLayout->addWidget(m_sudoCheck, 6, 0, 1, 4);

    userLayout->setColumnStretch(1, 1);
    userLayout->setColumnStretch(3, 1);
    mainLayout->addWidget(userCard);

    // =========================================================================
    // Tarjeta 3: Asignación de grupos adicionales de Slackware
    // =========================================================================
    auto* groupsCard = new QFrame(this);
    groupsCard->setObjectName(QStringLiteral("cardFrame"));
    auto* groupsOuterLayout = new QVBoxLayout(groupsCard);
    groupsOuterLayout->setContentsMargins(20, 14, 20, 14);
    groupsOuterLayout->setSpacing(8);

    auto* groupsHeaderRow = new QHBoxLayout();
    auto* groupsHeader = new QLabel(QStringLiteral("3. Grupos Adicionales del Usuario"), groupsCard);
    groupsHeader->setObjectName(QStringLiteral("sectionHeader"));

    m_recommendedGroupsBtn = new QPushButton(QStringLiteral("Recomendados (Escritorio)"), groupsCard);
    m_recommendedGroupsBtn->setObjectName(QStringLiteral("secondaryButton"));

    m_minimalGroupsBtn = new QPushButton(QStringLiteral("Mínimo (Servidor)"), groupsCard);
    m_minimalGroupsBtn->setObjectName(QStringLiteral("secondaryButton"));

    groupsHeaderRow->addWidget(groupsHeader);
    groupsHeaderRow->addStretch();
    groupsHeaderRow->addWidget(m_recommendedGroupsBtn);
    groupsHeaderRow->addWidget(m_minimalGroupsBtn);
    groupsOuterLayout->addLayout(groupsHeaderRow);

    auto* groupsGrid = new QGridLayout();
    groupsGrid->setHorizontalSpacing(18);
    groupsGrid->setVerticalSpacing(6);

    int row = 0;
    int col = 0;
    for (const GroupDefinition& def : kSlackwareGroups) {
        const QString groupName = QString::fromLatin1(def.name);
        auto* cb = new QCheckBox(
            QStringLiteral("%1 — %2").arg(groupName, QString::fromUtf8(def.description)),
            groupsCard);
        cb->setChecked(def.defaultChecked);
        m_groupChecks.insert(groupName, cb);

        groupsGrid->addWidget(cb, row, col);
        col++;
        if (col >= 2) {
            col = 0;
            row++;
        }

        connect(cb, &QCheckBox::toggled, this, &UserModule::updateValidationState);
    }

    groupsOuterLayout->addLayout(groupsGrid);
    mainLayout->addWidget(groupsCard);
    mainLayout->addStretch();

    // Conexiones de visibilidad de contraseñas
    connect(m_showRootPassCheck, &QCheckBox::toggled, this, [this](bool checked) {
        const auto mode = checked ? QLineEdit::Normal : QLineEdit::Password;
        m_rootPassEdit->setEchoMode(mode);
        m_rootPassConfirmEdit->setEchoMode(mode);
    });

    connect(m_showUserPassCheck, &QCheckBox::toggled, this, [this](bool checked) {
        const auto mode = checked ? QLineEdit::Normal : QLineEdit::Password;
        m_userPassEdit->setEchoMode(mode);
        m_userPassConfirmEdit->setEchoMode(mode);
    });

    // Conexiones de validación en vivo
    connect(m_hostnameEdit, &QLineEdit::textChanged, this, [this](const QString&) { updateValidationState(); });
    connect(m_rootPassEdit, &QLineEdit::textChanged, this, [this](const QString&) { updateValidationState(); });
    connect(m_rootPassConfirmEdit, &QLineEdit::textChanged, this, [this](const QString&) { updateValidationState(); });
    connect(m_usernameEdit, &QLineEdit::textChanged, this, [this](const QString&) { updateValidationState(); });
    connect(m_userPassEdit, &QLineEdit::textChanged, this, [this](const QString&) { updateValidationState(); });
    connect(m_userPassConfirmEdit, &QLineEdit::textChanged, this, [this](const QString&) { updateValidationState(); });
    connect(m_shellCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) { updateValidationState(); });
    connect(m_desktopCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) { updateValidationState(); });

    connect(m_sudoCheck, &QCheckBox::toggled, this, &UserModule::onSudoToggled);
    connect(m_recommendedGroupsBtn, &QPushButton::clicked, this, &UserModule::onSelectRecommendedGroups);
    connect(m_minimalGroupsBtn, &QPushButton::clicked, this, &UserModule::onSelectMinimalGroups);

    onSudoToggled(m_sudoCheck->isChecked());
}

void UserModule::populateDesktopOptions(const QStringList& installedDesktops) {
    const QString prevSelection = m_desktopCombo->currentData().toString();
    m_desktopCombo->blockSignals(true);
    m_desktopCombo->clear();

    const QStringList candidates = installedDesktops.isEmpty()
                                       ? QStringList{QStringLiteral("kde"),
                                                     QStringLiteral("xfce"),
                                                     QStringLiteral("blackbox"),
                                                     QStringLiteral("fluxbox"),
                                                     QStringLiteral("windowmaker")}
                                       : installedDesktops;

    for (const QString& de : candidates) {
        m_desktopCombo->addItem(desktopDisplayLabel(de), de);
    }

    const int prevIdx = m_desktopCombo->findData(prevSelection);
    if (prevIdx >= 0) {
        m_desktopCombo->setCurrentIndex(prevIdx);
    }
    m_desktopCombo->blockSignals(false);
}

void UserModule::onEnter(InstallContext* context) {
    if (context) {
        populateDesktopOptions(context->desktopEnvironments);

        if (!context->hostname.isEmpty()) {
            m_hostnameEdit->setText(context->hostname);
        }
        if (!context->timezone.isEmpty()) {
            const int tzIdx = m_timezoneCombo->findText(context->timezone);
            if (tzIdx >= 0) {
                m_timezoneCombo->setCurrentIndex(tzIdx);
            } else {
                m_timezoneCombo->setCurrentText(context->timezone);
            }
        }
        if (!context->username.isEmpty()) {
            m_usernameEdit->setText(context->username);
        }
        if (!context->userFullName.isEmpty()) {
            m_fullNameEdit->setText(context->userFullName);
        }

        const int shellIdx = m_shellCombo->findData(context->userShell);
        if (shellIdx >= 0) {
            m_shellCombo->setCurrentIndex(shellIdx);
        }

        const int deIdx = m_desktopCombo->findData(context->defaultDesktop);
        if (deIdx >= 0) {
            m_desktopCombo->setCurrentIndex(deIdx);
        } else if (m_desktopCombo->count() > 0) {
            m_desktopCombo->setCurrentIndex(0);
        }

        m_graphicalLoginCheck->setChecked(context->graphicalLogin);
        m_sudoCheck->setChecked(context->enableSudo);

        if (!context->userGroups.isEmpty()) {
            for (auto it = m_groupChecks.begin(); it != m_groupChecks.end(); ++it) {
                it.value()->setChecked(context->userGroups.contains(it.key()));
            }
        }
    }

    updateValidationState();
}

void UserModule::onSudoToggled(bool checked) {
    if (QCheckBox* wheelCheck = m_groupChecks.value(QStringLiteral("wheel"), nullptr)) {
        if (checked) {
            wheelCheck->setChecked(true);
        }
        wheelCheck->setEnabled(!checked);
    }
    updateValidationState();
}

void UserModule::onSelectRecommendedGroups() {
    for (const GroupDefinition& def : kSlackwareGroups) {
        const QString name = QString::fromLatin1(def.name);
        if (QCheckBox* cb = m_groupChecks.value(name, nullptr)) {
            cb->setChecked(def.defaultChecked);
        }
    }
    if (m_sudoCheck->isChecked()) {
        onSudoToggled(true);
    }
}

void UserModule::onSelectMinimalGroups() {
    for (auto it = m_groupChecks.begin(); it != m_groupChecks.end(); ++it) {
        const bool keep = (it.key() == QStringLiteral("wheel") && m_sudoCheck->isChecked());
        it.value()->setChecked(keep);
    }
}

bool UserModule::isHostnameValid() const {
    static const QRegularExpression hostRegex(
        QStringLiteral("^[a-zA-Z0-9]([a-zA-Z0-9-]{0,61}[a-zA-Z0-9])?$"));
    return hostRegex.match(m_hostnameEdit->text().trimmed()).hasMatch();
}

bool UserModule::isRootPasswordValid() const {
    const QString p1 = m_rootPassEdit->text();
    const QString p2 = m_rootPassConfirmEdit->text();
    return p1.length() >= kMinPasswordLength && p1 == p2;
}

bool UserModule::isUsernameValid() const {
    static const QRegularExpression userRegex(
        QStringLiteral("^[a-z_][a-z0-9_-]{0,31}$"));
    const QString user = m_usernameEdit->text().trimmed();
    return user != QStringLiteral("root") && userRegex.match(user).hasMatch();
}

bool UserModule::isUserPasswordValid() const {
    const QString p1 = m_userPassEdit->text();
    const QString p2 = m_userPassConfirmEdit->text();
    return p1.length() >= kMinPasswordLength && p1 == p2;
}

QStringList UserModule::selectedGroups() const {
    QStringList groups;
    for (const GroupDefinition& def : kSlackwareGroups) {
        const QString name = QString::fromLatin1(def.name);
        if (QCheckBox* cb = m_groupChecks.value(name, nullptr)) {
            if (cb->isChecked()) {
                groups.append(name);
            }
        }
    }
    if (m_sudoCheck->isChecked() && !groups.contains(QStringLiteral("wheel"))) {
        groups.prepend(QStringLiteral("wheel"));
    }
    return groups;
}

void UserModule::updateValidationState() {
    const QString r1 = m_rootPassEdit->text();
    const QString r2 = m_rootPassConfirmEdit->text();
    if (r1.isEmpty() && r2.isEmpty()) {
        m_rootStatusLabel->setText(QStringLiteral("Ingrese y confirme la contraseña de root."));
        m_rootStatusLabel->setStyleSheet(QStringLiteral("color: #475569;"));
    } else if (r1.length() < kMinPasswordLength) {
        m_rootStatusLabel->setText(QStringLiteral("La contraseña de root debe tener al menos 6 caracteres."));
        m_rootStatusLabel->setStyleSheet(QStringLiteral("color: #b45309;"));
    } else if (r1 != r2) {
        m_rootStatusLabel->setText(QStringLiteral("Las contraseñas de root no coinciden."));
        m_rootStatusLabel->setStyleSheet(QStringLiteral("color: #b91c1c; font-weight: 600;"));
    } else {
        m_rootStatusLabel->setText(QStringLiteral("Contraseña de root verificada."));
        m_rootStatusLabel->setStyleSheet(QStringLiteral("color: #15803d; font-weight: 600;"));
    }

    const QString user = m_usernameEdit->text().trimmed();
    const QString u1 = m_userPassEdit->text();
    const QString u2 = m_userPassConfirmEdit->text();
    if (user.isEmpty()) {
        m_userStatusLabel->setText(QStringLiteral("Ingrese el nombre de usuario en minúsculas."));
        m_userStatusLabel->setStyleSheet(QStringLiteral("color: #475569;"));
    } else if (!isUsernameValid()) {
        m_userStatusLabel->setText(QStringLiteral("Usuario inválido (use solo letras minúsculas, números, '_' o '-')."));
        m_userStatusLabel->setStyleSheet(QStringLiteral("color: #b91c1c; font-weight: 600;"));
    } else if (u1.length() < kMinPasswordLength) {
        m_userStatusLabel->setText(QStringLiteral("La contraseña del usuario debe tener al menos 6 caracteres."));
        m_userStatusLabel->setStyleSheet(QStringLiteral("color: #b45309;"));
    } else if (u1 != u2) {
        m_userStatusLabel->setText(QStringLiteral("Las contraseñas del usuario no coinciden."));
        m_userStatusLabel->setStyleSheet(QStringLiteral("color: #b91c1c; font-weight: 600;"));
    } else {
        m_userStatusLabel->setText(
            QStringLiteral("Cuenta '%1' lista (%2 | %3).")
                .arg(user,
                     m_shellCombo->currentData().toString(),
                     m_desktopCombo->currentData().toString()));
        m_userStatusLabel->setStyleSheet(QStringLiteral("color: #15803d; font-weight: 600;"));
    }

    notifyStateChanged();
}

bool UserModule::isComplete() const {
    return isHostnameValid() &&
           isRootPasswordValid() &&
           isUsernameValid() &&
           isUserPasswordValid() &&
           !m_shellCombo->currentData().toString().isEmpty() &&
           !m_desktopCombo->currentData().toString().isEmpty();
}

bool UserModule::validate(InstallContext* context, QString* errorMessage) {
    if (!context) {
        return false;
    }

    if (!isHostnameValid()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Ingrese un nombre de equipo (hostname) válido (letras, números y guiones).");
        }
        return false;
    }

    if (!isRootPasswordValid()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("La contraseña de root debe tener al menos 6 caracteres y coincidir en ambos campos.");
        }
        return false;
    }

    if (!isUsernameValid()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("El nombre de usuario debe comenzar con letra minúscula y no puede ser 'root'.");
        }
        return false;
    }

    if (!isUserPasswordValid()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("La contraseña del usuario debe tener al menos 6 caracteres y coincidir en ambos campos.");
        }
        return false;
    }

    context->hostname = m_hostnameEdit->text().trimmed();
    context->timezone = m_timezoneCombo->currentText().trimmed();
    context->rootPassword = m_rootPassEdit->text();
    context->username = m_usernameEdit->text().trimmed();
    context->userFullName = m_fullNameEdit->text().trimmed();
    context->userPassword = m_userPassEdit->text();
    context->userShell = m_shellCombo->currentData().toString();
    context->defaultDesktop = m_desktopCombo->currentData().toString();
    context->graphicalLogin = m_graphicalLoginCheck->isChecked();
    context->enableSudo = m_sudoCheck->isChecked();
    context->userGroups = selectedGroups();

    return true;
}
