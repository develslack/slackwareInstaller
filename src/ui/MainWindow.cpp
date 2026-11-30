#include "MainWindow.h"
#include "core/ConfigStorage.h"
#include "core/DisplayManager.h"
#include "modules/IInstallerModule.h"
#include "modules/NetworkModule.h"
#include "modules/SummaryModule.h"
#include "modules/WelcomeModule.h"
#include "modules/UserModule.h"
#include "modules/DiskModule.h"
#include "modules/ProfileModule.h"

#include <QApplication>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QScreen>
#include <QScrollArea>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QtGlobal>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent) {
    setupUi();
    applyTheme(1.0);

    // Registro secuencial de módulos del asistente
    registerModule(new WelcomeModule(this));
    registerModule(new NetworkModule(this));
    // Siguientes módulos a integrar antes del resumen:
    registerModule(new DiskModule(this));
    registerModule(new ProfileModule(this));
    registerModule(new UserModule(this));
    registerModule(new SummaryModule(this));
    // registerModule(new InstallModule(this));

    if (!m_modules.isEmpty()) {
        goToStep(0);
    }
}

MainWindow::~MainWindow() = default;

void MainWindow::setupUi() {
    setWindowTitle(QStringLiteral("Slackware Linux 15.0 — Instalador Gráfico"));

    auto* central = new QWidget(this);
    setCentralWidget(central);

    auto* rootLayout = new QHBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // Panel lateral izquierdo (Marca + Pasos)
    m_sidebar = new QFrame(central);
    m_sidebar->setObjectName(QStringLiteral("sidebarFrame"));
    m_sidebar->setFixedWidth(250);

    m_sidebarLayout = new QVBoxLayout(m_sidebar);
    m_sidebarLayout->setContentsMargins(20, 28, 20, 20);
    m_sidebarLayout->setSpacing(16);

    auto* brandTitle = new QLabel(QStringLiteral("SLACKWARE"), m_sidebar);
    brandTitle->setObjectName(QStringLiteral("brandTitle"));

    auto* brandSub = new QLabel(QStringLiteral("NetInstaller 15.0"), m_sidebar);
    brandSub->setObjectName(QStringLiteral("brandSubtitle"));

    m_stepList = new QListWidget(m_sidebar);
    m_stepList->setObjectName(QStringLiteral("stepList"));
    m_stepList->setFocusPolicy(Qt::NoFocus);
    m_stepList->setSelectionMode(QAbstractItemView::NoSelection);

    auto* versionLabel = new QLabel(QStringLiteral("v" APP_VERSION), m_sidebar);
    versionLabel->setObjectName(QStringLiteral("versionLabel"));

    m_sidebarLayout->addWidget(brandTitle);
    m_sidebarLayout->addWidget(brandSub);
    m_sidebarLayout->addSpacing(12);
    m_sidebarLayout->addWidget(m_stepList, 1);
    m_sidebarLayout->addWidget(versionLabel);

    // Área derecha (Contenido desplazable del módulo + Banner error + Barra de botones)
    auto* contentArea = new QWidget(central);
    auto* contentLayout = new QVBoxLayout(contentArea);
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->setSpacing(0);

    m_stack = new QStackedWidget(contentArea);

    auto* scrollArea = new QScrollArea(contentArea);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scrollArea->setWidget(m_stack);

    m_errorBanner = new QLabel(contentArea);
    m_errorBanner->setObjectName(QStringLiteral("errorBanner"));
    m_errorBanner->setWordWrap(true);
    m_errorBanner->setVisible(false);

    auto* navBar = new QFrame(contentArea);
    navBar->setObjectName(QStringLiteral("navBar"));
    m_navLayout = new QHBoxLayout(navBar);
    m_navLayout->setContentsMargins(24, 14, 24, 14);
    m_navLayout->setSpacing(12);

    m_cancelBtn = new QPushButton(QStringLiteral("Salir"), navBar);
    m_cancelBtn->setObjectName(QStringLiteral("secondaryButton"));

    m_configStatusLabel = new QLabel(
        QStringLiteral("Configuración: pendiente de guardar"), navBar);
    m_configStatusLabel->setObjectName(QStringLiteral("configStatusLabel"));

    m_backBtn = new QPushButton(QStringLiteral("Atrás"), navBar);
    m_backBtn->setObjectName(QStringLiteral("secondaryButton"));

    m_nextBtn = new QPushButton(QStringLiteral("Siguiente"), navBar);
    m_nextBtn->setObjectName(QStringLiteral("primaryButton"));

    m_navLayout->addWidget(m_cancelBtn);
    m_navLayout->addSpacing(12);
    m_navLayout->addWidget(m_configStatusLabel);
    m_navLayout->addStretch();
    m_navLayout->addWidget(m_backBtn);
    m_navLayout->addWidget(m_nextBtn);

    contentLayout->addWidget(scrollArea, 1);
    contentLayout->addWidget(m_errorBanner);
    contentLayout->addWidget(navBar);

    rootLayout->addWidget(m_sidebar);
    rootLayout->addWidget(contentArea, 1);

    connect(m_cancelBtn, &QPushButton::clicked, this, &MainWindow::onCancelClicked);
    connect(m_backBtn, &QPushButton::clicked, this, &MainWindow::onBackClicked);
    connect(m_nextBtn, &QPushButton::clicked, this, &MainWindow::onNextClicked);
}

void MainWindow::setInitialContext(const InstallContext& context) {
    m_context = context;
    if (m_currentIndex >= 0 && m_currentIndex < m_modules.size()) {
        m_modules[m_currentIndex]->onEnter(&m_context);
        m_nextBtn->setEnabled(m_modules[m_currentIndex]->isComplete());
    }
}

void MainWindow::adaptToScreen(QScreen* screen, bool fullScreen) {
    if (!screen) {
        return;
    }

    const DisplayInfo info = DisplayManager::detectDisplay(screen);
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
    m_context.displayConnector = info.connectorName;
    m_context.displayScaleFactor = info.scaleFactor;

    const QRect avail = fullScreen ? screen->geometry() : screen->availableGeometry();

    int sidebarWidth = 250;
    int sideMargin = 20;
    double uiScale = 1.0;

    switch (info.tier) {
    case ScreenTier::Compact:
        sidebarWidth = 185;
        sideMargin = 12;
        uiScale = 0.90;
        break;
    case ScreenTier::Standard:
        sidebarWidth = 250;
        sideMargin = 20;
        uiScale = 1.0;
        break;
    case ScreenTier::HiDPI:
        sidebarWidth = 290;
        sideMargin = 24;
        uiScale = 1.15;
        break;
    }

    if (m_sidebar) {
        m_sidebar->setFixedWidth(sidebarWidth);
    }
    if (m_sidebarLayout) {
        m_sidebarLayout->setContentsMargins(sideMargin, sideMargin + 6, sideMargin, sideMargin);
    }
    if (m_navLayout) {
        m_navLayout->setContentsMargins(sideMargin + 4, 12, sideMargin + 4, 12);
    }

    applyTheme(uiScale);

    if (fullScreen) {
        const QRect fullGeom = screen->geometry();
        setGeometry(fullGeom);
        resize(fullGeom.size());
        showFullScreen();
    } else {
        const int targetW = qBound(760, qRound(avail.width() * 0.78), 1360);
        const int targetH = qBound(540, qRound(avail.height() * 0.80), 860);
        resize(targetW, targetH);
    }
}

void MainWindow::registerModule(IInstallerModule* module) {
    if (!module) {
        return;
    }
    const int stepNumber = m_modules.size() + 1;
    m_modules.append(module);
    m_stack->addWidget(module->widget());
    m_stepList->addItem(QStringLiteral("%1. %2").arg(stepNumber).arg(module->title()));

    module->setStateChangedCallback([this, module](bool) {
        if (m_currentIndex >= 0 && m_modules[m_currentIndex] == module) {
            m_nextBtn->setEnabled(module->isComplete());
        }
    });
}

void MainWindow::goToStep(int index) {
    if (index < 0 || index >= m_modules.size()) {
        return;
    }

    clearValidationError();
    m_currentIndex = index;
    m_stack->setCurrentIndex(index);

    for (int i = 0; i < m_stepList->count(); ++i) {
        QListWidgetItem* item = m_stepList->item(i);
        QFont f = item->font();
        f.setBold(i == index);
        item->setFont(f);
        if (i < index) {
            item->setForeground(QColor(QStringLiteral("#7dd3fc")));
        } else if (i == index) {
            item->setForeground(QColor(QStringLiteral("#ffffff")));
        } else {
            item->setForeground(QColor(QStringLiteral("#94a3b8")));
        }
    }

    m_backBtn->setEnabled(index > 0);
    const bool isLast = (index == m_modules.size() - 1);
    m_nextBtn->setText(isLast ? QStringLiteral("Instalar") : QStringLiteral("Siguiente"));

    m_modules[index]->onEnter(&m_context);
    m_nextBtn->setEnabled(m_modules[index]->isComplete());
}

void MainWindow::onBackClicked() {
    if (m_currentIndex > 0) {
        goToStep(m_currentIndex - 1);
    }
}

void MainWindow::onNextClicked() {
    if (m_currentIndex < 0 || m_currentIndex >= m_modules.size()) {
        return;
    }

    QString errorMsg;
    if (!m_modules[m_currentIndex]->validate(&m_context, &errorMsg)) {
        showValidationError(errorMsg.isEmpty()
                                ? QStringLiteral("Complete los campos requeridos antes de continuar.")
                                : errorMsg);
        return;
    }

    clearValidationError();

    // Guardar estado acumulado de forma atómica en slackware-install.conf
    QString saveErr;
    if (ConfigStorage::saveContext(m_context, m_currentIndex + 1, &saveErr)) {
        m_configStatusLabel->setText(
            QStringLiteral("Guardado en: %1").arg(m_context.configFilePath));
    } else {
        showValidationError(saveErr);
        return;
    }

    if (m_currentIndex + 1 < m_modules.size()) {
        goToStep(m_currentIndex + 1);
    } else {
        qApp->quit();
    }
}

void MainWindow::onCancelClicked() {
    qApp->quit();
}

void MainWindow::showValidationError(const QString& message) {
    m_errorBanner->setText(message);
    m_errorBanner->setVisible(true);
}

void MainWindow::clearValidationError() {
    m_errorBanner->clear();
    m_errorBanner->setVisible(false);
}

void MainWindow::applyTheme(double uiScale) {
    const int baseFont = qRound(13 * uiScale);
    const int brandFont = qRound(20 * uiScale);
    const int titleFont = qRound(22 * uiScale);
    const int sectionFont = qRound(14 * uiScale);
    const int btnPadV = qRound(8 * uiScale);
    const int btnPadH = qRound(20 * uiScale);

    const QString qss = QStringLiteral(R"(

        QTableWidget {
            background-color: #ffffff;
            border: 1px solid #cbd5e1;
            border-radius: 5px;
            gridline-color: #e2e8f0;
        }
        QHeaderView::section {
            background-color: #f1f5f9;
            color: #0f172a;
            font-weight: bold;
            padding: 6px 8px;
            border: none;
            border-bottom: 1px solid #cbd5e1;
        }
        QMainWindow, QWidget {
            background-color: #f4f6f9;
            color: #1e293b;
            font-size: %1px;
        }
        #sidebarFrame {
            background-color: #161d2b;
            border-right: 1px solid #0f172a;
        }
        #brandTitle {
            background: transparent;
            color: #f8fafc;
            font-size: %2px;
            font-weight: bold;
            letter-spacing: 2px;
        }
        #brandSubtitle {
            background: transparent;
            color: #38bdf8;
            font-size: 12px;
            font-weight: 600;
        }
        #versionLabel {
            background: transparent;
            color: #64748b;
            font-size: 11px;
        }
        #stepList {
            background: transparent;
            border: none;
            outline: none;
        }
        #stepList::item {
            padding: 10px 6px;
            border-radius: 6px;
        }
        #pageTitle {
            font-size: %3px;
            font-weight: bold;
            color: #0f172a;
        }
        #pageSubtitle {
            font-size: %1px;
            color: #475569;
        }
        #cardFrame {
            background-color: #ffffff;
            border: 1px solid #dbe2ea;
            border-radius: 8px;
        }
        #sectionHeader {
            background: transparent;
            font-size: %4px;
            font-weight: bold;
            color: #0f172a;
        }
        QFrame QLabel {
            background: transparent;
        }
        QComboBox {
            background-color: #ffffff;
            border: 1px solid #cbd5e1;
            border-radius: 5px;
            padding: 6px 10px;
            min-height: 24px;
        }
        QLineEdit {
            background-color: #ffffff;
            border: 1px solid #cbd5e1;
            border-radius: 5px;
            padding: 6px 10px;
            min-height: 24px;
        }
        QLineEdit:focus {
            border-color: #2563eb;
        }
        QLineEdit:disabled {
            background-color: #f1f5f9;
            color: #94a3b8;
        }
        QCheckBox {
            spacing: 8px;
            color: #1e293b;
        }
        QCheckBox::indicator {
            width: 17px;
            height: 17px;
            border: 1px solid #94a3b8;
            border-radius: 4px;
            background-color: #ffffff;
        }
        QCheckBox::indicator:checked {
            background-color: #2563eb;
            border-color: #2563eb;
        }
        QRadioButton {
            spacing: 8px;
            color: #1e293b;
        }
        QComboBox:focus {
            border-color: #2563eb;
        }
        #navBar {
            background-color: #ffffff;
            border-top: 1px solid #dbe2ea;
        }
        #configStatusLabel {
            background: transparent;
            color: #475569;
            font-size: 12px;
        }
        QPushButton {
            padding: %5px %6px;
            border-radius: 6px;
            font-weight: 600;
            min-width: 96px;
        }
        #primaryButton {
            background-color: #2563eb;
            color: #ffffff;
            border: none;
        }
        #primaryButton:hover {
            background-color: #1d4ed8;
        }
        #primaryButton:disabled {
            background-color: #94a3b8;
            color: #f1f5f9;
        }
        #secondaryButton {
            background-color: #e2e8f0;
            color: #1e293b;
            border: none;
        }
        #secondaryButton:hover {
            background-color: #cbd5e1;
        }
        #secondaryButton:disabled {
            color: #94a3b8;
            background-color: #f1f5f9;
        }
        #errorBanner {
            background-color: #fee2e2;
            color: #991b1b;
            border-top: 1px solid #fca5a5;
            padding: 10px 24px;
            font-weight: 600;
        }

    )").arg(baseFont).arg(brandFont).arg(titleFont).arg(sectionFont).arg(btnPadV).arg(btnPadH);

    setStyleSheet(qss);
}
