#pragma once

#include <QFrame>
#include <QMap>
#include <QStringList>
#include <QWidget>
#include "IInstallerModule.h"
#include "core/PackageEngine.h"

class QCheckBox;
class QLabel;
class QPushButton;
class QRadioButton;

class ProfileOptionCard : public QFrame {
    Q_OBJECT

public:
    explicit ProfileOptionCard(SystemProfile profile,
                               const QString& title,
                               const QString& subtitle,
                               QWidget* parent = nullptr);

    SystemProfile profile() const { return m_profile; }
    bool isSelected() const { return m_selected; }
    void setSelected(bool selected);

signals:
    void cardClicked(SystemProfile profile);

protected:
    void mousePressEvent(QMouseEvent* event) override;

private:
    SystemProfile m_profile;
    bool m_selected = false;
    QLabel* m_iconLabel = nullptr;
    QRadioButton* m_radio = nullptr;
    QLabel* m_descLabel = nullptr;
};

class ProfileModule : public QWidget, public IInstallerModule {
    Q_OBJECT

public:
    explicit ProfileModule(QWidget* parent = nullptr);

    QString title() const override { return QStringLiteral("Perfiles y Paquetes"); }
    QWidget* widget() override { return this; }

    void onEnter(InstallContext* context) override;
    bool isComplete() const override;
    bool validate(InstallContext* context, QString* errorMessage) override;

private slots:
    void onProfileSelected(SystemProfile profile);
    void recalculateSelection();
    void onInspectPackagesClicked();

private:
    void setupUi();
    SystemProfile currentSelectedProfile() const;
    QStringList selectedDesktops() const;
    QStringList selectedExtraSeries() const;
    qint64 availableRootPartitionBytes() const;

    InstallContext* m_context = nullptr;
    SystemProfile m_selectedProfile = SystemProfile::Workstation;
    PackageResolutionResult m_lastResolution;

    // Tarjetas visuales con icono descriptivo para cada perfil
    QMap<SystemProfile, ProfileOptionCard*> m_profileCards;
    QLabel* m_profileDetailLabel = nullptr;

    // Selector de entornos gráficos (multi-selección en Power Station)
    QMap<QString, QCheckBox*> m_desktopChecks;
    QLabel* m_desktopHintLabel = nullptr;

    // Series opcionales adicionales (k, t, e)
    QCheckBox* m_extraKernelSrcCheck = nullptr;
    QCheckBox* m_extraTexCheck = nullptr;
    QCheckBox* m_extraEmacsCheck = nullptr;

    // Resumen de cálculo de descarga y espacio en disco
    QLabel* m_statsLabel = nullptr;
    QLabel* m_diskSpaceWarningLabel = nullptr;
    QPushButton* m_inspectPackagesBtn = nullptr;
};
