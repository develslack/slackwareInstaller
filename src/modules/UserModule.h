#pragma once

#include <QMap>
#include <QStringList>
#include <QWidget>
#include "IInstallerModule.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;

class UserModule : public QWidget, public IInstallerModule {
    Q_OBJECT

public:
    explicit UserModule(QWidget* parent = nullptr);

    QString title() const override { return QStringLiteral("Usuarios y Seguridad"); }
    QWidget* widget() override { return this; }

    void onEnter(InstallContext* context) override;
    bool isComplete() const override;
    bool validate(InstallContext* context, QString* errorMessage) override;

private slots:
    void onSudoToggled(bool checked);
    void onSelectRecommendedGroups();
    void onSelectMinimalGroups();
    void updateValidationState();

private:
    void setupUi();
    bool isHostnameValid() const;
    bool isRootPasswordValid() const;
    bool isUsernameValid() const;
    bool isUserPasswordValid() const;
    QStringList selectedGroups() const;

    // Identidad del equipo y root
    QLineEdit* m_hostnameEdit = nullptr;
    QComboBox* m_timezoneCombo = nullptr;
    QLineEdit* m_rootPassEdit = nullptr;
    QLineEdit* m_rootPassConfirmEdit = nullptr;
    QCheckBox* m_showRootPassCheck = nullptr;
    QLabel* m_rootStatusLabel = nullptr;

    // Usuario normal y sudo
    QLineEdit* m_fullNameEdit = nullptr;
    QLineEdit* m_usernameEdit = nullptr;
    QLineEdit* m_userPassEdit = nullptr;
    QLineEdit* m_userPassConfirmEdit = nullptr;
    QCheckBox* m_showUserPassCheck = nullptr;
    QCheckBox* m_sudoCheck = nullptr;
    QLabel* m_userStatusLabel = nullptr;

    // Grupos de sistema Slackware
    QMap<QString, QCheckBox*> m_groupChecks;
    QPushButton* m_recommendedGroupsBtn = nullptr;
    QPushButton* m_minimalGroupsBtn = nullptr;
};
