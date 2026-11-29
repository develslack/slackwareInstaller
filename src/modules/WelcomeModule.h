#pragma once

#include <QWidget>
#include "IInstallerModule.h"

class QComboBox;
class QLabel;

class WelcomeModule : public QWidget, public IInstallerModule {
    Q_OBJECT

public:
    explicit WelcomeModule(QWidget* parent = nullptr);

    QString title() const override { return QStringLiteral("Bienvenida"); }
    QWidget* widget() override { return this; }

    void onEnter(InstallContext* context) override;
    bool isComplete() const override;
    bool validate(InstallContext* context, QString* errorMessage) override;

private:
    void setupUi();
    void probeInitialHardware(InstallContext* context);

    bool m_hasDetectedDisks = false;

    QLabel* m_videoStatusLabel = nullptr;
    QLabel* m_inputStatusLabel = nullptr;
    QLabel* m_diskStatusLabel = nullptr;
    QLabel* m_netStatusLabel = nullptr;
    QLabel* m_firmwareStatusLabel = nullptr;

    QComboBox* m_languageCombo = nullptr;
    QComboBox* m_keymapCombo = nullptr;
};
