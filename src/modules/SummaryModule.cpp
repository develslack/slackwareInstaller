#include "SummaryModule.h"
#include "core/ConfigStorage.h"
#include "core/InstallContext.h"

#include <QFrame>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

SummaryModule::SummaryModule(QWidget* parent)
    : QWidget(parent) {
    setupUi();
}

void SummaryModule::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(32, 28, 32, 24);
    mainLayout->setSpacing(18);

    auto* titleLabel = new QLabel(QStringLiteral("Resumen de Configuración e Instalación"), this);
    titleLabel->setObjectName(QStringLiteral("pageTitle"));

    auto* subtitleLabel = new QLabel(
        QStringLiteral("Revise detenidamente todos los parámetros recopilados en cada etapa. "
                       "Al confirmar se ejecutará el particionado, formateo, instalación de paquetes y creación de usuarios."),
        this);
    subtitleLabel->setObjectName(QStringLiteral("pageSubtitle"));
    subtitleLabel->setWordWrap(true);

    mainLayout->addWidget(titleLabel);
    mainLayout->addWidget(subtitleLabel);

    auto* summaryCard = new QFrame(this);
    summaryCard->setObjectName(QStringLiteral("cardFrame"));
    auto* cardLayout = new QVBoxLayout(summaryCard);
    cardLayout->setContentsMargins(20, 16, 20, 16);
    cardLayout->setSpacing(12);

    auto* headerLabel = new QLabel(QStringLiteral("Configuración seleccionada"), summaryCard);
    headerLabel->setObjectName(QStringLiteral("sectionHeader"));

    m_summaryHtmlLabel = new QLabel(summaryCard);
    m_summaryHtmlLabel->setWordWrap(true);
    m_summaryHtmlLabel->setTextFormat(Qt::RichText);

    cardLayout->addWidget(headerLabel);
    cardLayout->addWidget(m_summaryHtmlLabel);
    mainLayout->addWidget(summaryCard);

    auto* confCard = new QFrame(this);
    confCard->setObjectName(QStringLiteral("cardFrame"));
    auto* confLayout = new QVBoxLayout(confCard);
    confLayout->setContentsMargins(20, 16, 20, 16);
    confLayout->setSpacing(10);

    m_configPathLabel = new QLabel(QStringLiteral("Archivo de configuración: pendiente"), confCard);
    m_configPathLabel->setObjectName(QStringLiteral("sectionHeader"));
    m_configPathLabel->setWordWrap(true);

    m_rawConfPreview = new QPlainTextEdit(confCard);
    m_rawConfPreview->setReadOnly(true);
    m_rawConfPreview->setMinimumHeight(150);
    m_rawConfPreview->setStyleSheet(QStringLiteral(
        "QPlainTextEdit { background-color: #0f172a; color: #e2e8f0; "
        "font-family: monospace; font-size: 12px; border-radius: 6px; padding: 8px; }"));

    confLayout->addWidget(m_configPathLabel);
    confLayout->addWidget(m_rawConfPreview);
    mainLayout->addWidget(confCard);

    mainLayout->addStretch();
}

void SummaryModule::onEnter(InstallContext* context) {
    if (!context) {
        m_allStepsVerified = false;
        notifyStateChanged();
        return;
    }

    const bool hasLocale = !context->language.isEmpty() && !context->keymap.isEmpty();
    const bool hasRepo = !context->mirrorUrl.isEmpty() && !context->packageCatalog.isEmpty();
    const bool hasDisk = !context->targetDisk.isEmpty() &&
                         !context->rootPartition.isEmpty() &&
                         !context->bootloader.isEmpty();
    const bool hasPackages = !context->resolvedPackages.isEmpty();
    const bool hasUser = !context->rootPassword.isEmpty() &&
                         !context->username.isEmpty() &&
                         !context->userPassword.isEmpty();

    m_allStepsVerified = hasLocale && hasRepo && hasDisk && hasPackages && hasUser;

    QStringList partDetails;
    if (!context->efiPartition.isEmpty()) {
        partDetails << QStringLiteral("EFI: %1").arg(context->efiPartition);
    }
    partDetails << QStringLiteral("/: %1 (%2)").arg(context->rootPartition, context->rootFilesystem);
    if (!context->swapPartition.isEmpty()) {
        partDetails << QStringLiteral("Swap: %1").arg(context->swapPartition);
    }
    partDetails << QStringLiteral("Bootloader: %1 (%2)")
                       .arg(context->bootloader.toUpper(), context->bootloaderTarget);

    const QString diskSummary = QStringLiteral("%1 [%2] — %3")
                                    .arg(context->targetDisk,
                                         context->autoPartition ? QStringLiteral("Automático") : QStringLiteral("Avanzado"),
                                         partDetails.join(QStringLiteral(" | ")));

    const QString profileSummary = QStringLiteral("%1 | Escritorios: %2 | %3 paquetes (Descarga: %4 MiB / Disco: %5 MiB)")
                                       .arg(context->profileDisplayName(),
                                            context->desktopEnvironments.join(QStringLiteral(", ")))
                                       .arg(context->resolvedPackages.size())
                                       .arg(context->totalDownloadKb / 1024LL)
                                       .arg(context->totalInstalledKb / 1024LL);

    const QString userSummary = QStringLiteral("Host: %1 | Usuario: %2 | Shell: %3 | Escritorio inicial: %4 (%5) | sudo: %6 | Grupos: %7")
                                    .arg(context->hostname,
                                         context->username,
                                         context->userShell,
                                         context->defaultDesktop,
                                         context->graphicalLogin ? QStringLiteral("Runlevel 4") : QStringLiteral("Runlevel 3"),
                                         context->enableSudo ? QStringLiteral("Sí") : QStringLiteral("No"),
                                         context->userGroups.join(QStringLiteral(", ")));

    const QString html = QStringLiteral(
        "<table cellspacing='6' cellpadding='2'>"
        "<tr><td><b>1. Idioma y Teclado:</b></td><td>%1 / %2</td></tr>"
        "<tr><td><b>2. Hardware y Firmware:</b></td><td>%3 (%4)</td></tr>"
        "<tr><td><b>3. Red y Repositorio:</b></td><td>%5 — %6 (%7 paquetes)</td></tr>"
        "<tr><td><b>4. Almacenamiento y Arranque:</b></td><td>%8</td></tr>"
        "<tr><td><b>5. Perfil de Sistema:</b></td><td>%9</td></tr>"
        "<tr><td><b>6. Usuarios y Sesión:</b></td><td>%10</td></tr>"
        "<tr><td><b>7. Zona Horaria:</b></td><td>%11</td></tr>"
        "</table>")
        .arg(context->language,
             context->keymap,
             context->isUefi ? QStringLiteral("UEFI") : QStringLiteral("BIOS Legacy"),
             context->screenResolution,
             context->useDhcp ? QStringLiteral("DHCP") : context->staticIp,
             context->mirrorUrl,
             QString::number(context->packageCatalog.size()),
             diskSummary,
             profileSummary,
             userSummary,
             context->timezone);

    m_summaryHtmlLabel->setText(html);

    m_configPathLabel->setText(
        QStringLiteral("Archivo guardado en: %1")
            .arg(context->configFilePath.isEmpty()
                     ? ConfigStorage::resolveConfigFilePath()
                     : context->configFilePath));

    m_rawConfPreview->setPlainText(ConfigStorage::serializeToConf(*context, 99));
    notifyStateChanged();
}

bool SummaryModule::isComplete() const {
    return m_allStepsVerified;
}

bool SummaryModule::validate(InstallContext* context, QString* errorMessage) {
    if (!context || !m_allStepsVerified) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Faltan etapas obligatorias por configurar antes de iniciar la instalación.");
        }
        return false;
    }

    if (!confirmAllSettings()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Instalación pausada. Puede volver atrás y modificar cualquier parámetro.");
        }
        return false;
    }

    if (!confirmDiskDestruction()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Operación cancelada. No se ha modificado ninguna partición.");
        }
        return false;
    }

    context->installationConfirmed = true;
    return true;
}

bool SummaryModule::confirmAllSettings() {
    QMessageBox msgBox(this);
    msgBox.setIcon(QMessageBox::Question);
    msgBox.setWindowTitle(QStringLiteral("Confirmar configuración"));
    msgBox.setText(QStringLiteral("¿Está seguro de continuar?"));
    msgBox.setInformativeText(
        QStringLiteral("Verifique que todas las configuraciones listadas sean las correctas."));

    QPushButton* acceptBtn = msgBox.addButton(QStringLiteral("Aceptar"), QMessageBox::AcceptRole);
    QPushButton* cancelBtn = msgBox.addButton(QStringLiteral("Cancelar"), QMessageBox::RejectRole);
    msgBox.setDefaultButton(acceptBtn);
    Q_UNUSED(cancelBtn);

    msgBox.exec();
    return msgBox.clickedButton() == acceptBtn;
}

bool SummaryModule::confirmDiskDestruction() {
    QMessageBox warnBox(this);
    warnBox.setIcon(QMessageBox::Warning);
    warnBox.setWindowTitle(QStringLiteral("Advertencia final — Formateo de particiones"));
    warnBox.setText(
        QStringLiteral("Se dará formato a las particiones seleccionadas, se perderán todos "
                       "los datos contenidos en ellas. ¿Procedemos a instalar el sistema?"));

    QPushButton* proceedBtn = warnBox.addButton(QStringLiteral("Aceptar e instalar"), QMessageBox::AcceptRole);
    QPushButton* cancelBtn = warnBox.addButton(QStringLiteral("Cancelar"), QMessageBox::RejectRole);
    warnBox.setDefaultButton(cancelBtn);

    warnBox.exec();
    return warnBox.clickedButton() == proceedBtn;
}
