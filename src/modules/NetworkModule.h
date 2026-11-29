#pragma once

#include <QVector>
#include <QWidget>
#include "IInstallerModule.h"
#include "core/PackageTypes.h"

class MirrorClient;
class QComboBox;
class QLabel;
class QLineEdit;
class QProgressBar;
class QPushButton;
class QRadioButton;

class NetworkModule : public QWidget, public IInstallerModule {
    Q_OBJECT

public:
    explicit NetworkModule(QWidget* parent = nullptr);

    QString title() const override { return QStringLiteral("Red y Repositorio"); }
    QWidget* widget() override { return this; }

    void onEnter(InstallContext* context) override;
    bool isComplete() const override;
    bool validate(InstallContext* context, QString* errorMessage) override;

private slots:
    void refreshInterfaces();
    void onIpModeToggled();
    void onApplyNetworkClicked();
    void onVersionChanged(int index);
    void onMirrorPresetChanged(int index);
    void onSyncMirrorClicked();
    void onDownloadProgress(qint64 received, qint64 total);
    void onIndexReady(const QVector<SlackPackageInfo>& packages, qint64 elapsedMs);
    void onIndexError(const QString& errorMessage);

private:
    void setupUi();
    void updateMirrorUrlFromPreset();
    QString normalizedMirrorUrl() const;

    InstallContext* m_context = nullptr;
    MirrorClient* m_mirrorClient = nullptr;
    QVector<SlackPackageInfo> m_cachedCatalog;
    QString m_syncedMirrorUrl;

    QComboBox* m_ifaceCombo = nullptr;
    QPushButton* m_refreshIfaceBtn = nullptr;
    QRadioButton* m_dhcpRadio = nullptr;
    QRadioButton* m_staticRadio = nullptr;
    QLineEdit* m_ipEdit = nullptr;
    QLineEdit* m_maskEdit = nullptr;
    QLineEdit* m_gwEdit = nullptr;
    QLineEdit* m_dnsEdit = nullptr;
    QPushButton* m_applyNetBtn = nullptr;
    QLabel* m_netFeedbackLabel = nullptr;

    QComboBox* m_versionCombo = nullptr;
    QComboBox* m_mirrorPresetCombo = nullptr;
    QLineEdit* m_mirrorUrlEdit = nullptr;
    QPushButton* m_syncBtn = nullptr;
    QProgressBar* m_syncProgress = nullptr;
    QLabel* m_syncStatusLabel = nullptr;
};
