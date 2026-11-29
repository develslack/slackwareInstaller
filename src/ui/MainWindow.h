#pragma once

#include <QMainWindow>
#include <QVector>
#include "core/InstallContext.h"

class IInstallerModule;
class QFrame;
class QHBoxLayout;
class QLabel;
class QListWidget;
class QPushButton;
class QScreen;
class QStackedWidget;
class QVBoxLayout;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

    void registerModule(IInstallerModule* module);
    void setInitialContext(const InstallContext& context);
    void adaptToScreen(QScreen* screen, bool fullScreen);

private slots:
    void onBackClicked();
    void onNextClicked();
    void onCancelClicked();

private:
    void setupUi();
    void applyTheme(double uiScale = 1.0);
    void goToStep(int index);
    void showValidationError(const QString& message);
    void clearValidationError();

    InstallContext m_context;
    QVector<IInstallerModule*> m_modules;
    int m_currentIndex = -1;

    QFrame* m_sidebar = nullptr;
    QVBoxLayout* m_sidebarLayout = nullptr;
    QHBoxLayout* m_navLayout = nullptr;

    QListWidget* m_stepList = nullptr;
    QStackedWidget* m_stack = nullptr;
    QLabel* m_errorBanner = nullptr;
    QLabel* m_configStatusLabel = nullptr;
    QPushButton* m_cancelBtn = nullptr;
    QPushButton* m_backBtn = nullptr;
    QPushButton* m_nextBtn = nullptr;
};
