#pragma once

#include <QString>
#include <QStringList>
#include <QVector>
#include <QWidget>
#include "IInstallerModule.h"
#include "core/InstallContext.h"

class QButtonGroup;
class QCheckBox;
class QComboBox;
class QLabel;
class QPushButton;
class QRadioButton;
class QStackedWidget;
class QTableWidget;

struct PartitionEntry {
    QString name;       // Ej: "sdb1" o "nvme0n1p1"
    QString path;       // Ej: "/dev/sdb1"
    qint64 sizeBytes = 0;
    QString fsType;     // Ej: "ext4", "vfat", "swap", "btrfs", "xfs", "reiserfs", ""
    QString mountPoint; // Ej: "/", "/boot/efi", ""
};

struct BlockDiskInfo {
    QString name;       // Ej: "sdb", "nvme0n1"
    QString path;       // Ej: "/dev/sdb", "/dev/nvme0n1"
    QString model;
    QString transport;
    QString tableType;  // "gpt", "dos" o ""
    qint64 sizeBytes = 0;
    bool isHostSystemDisk = false;
    QVector<PartitionEntry> partitions;
};

struct WorkingPartitionItem {
    bool isFreeSpace = false;
    int partNumber = 0;         // 0 si es espacio libre
    QString devicePath;         // Ej: "/dev/sdb1" o "Espacio libre"
    qint64 sizeBytes = 0;
    QString fsType;             // Ej: "ext4", "btrfs", "reiserfs", "xfs", "vfat", "swap"
    QString mountPoint;         // Ej: "/", "/boot/efi", "/home", "[swap]", ""
    QString action;             // "keep", "create", "format", "resize", "delete", "free"
    bool format = false;
    bool isPreexisting = false; // True si ya existía en el disco físico
};

class DiskModule : public QWidget, public IInstallerModule {
    Q_OBJECT

public:
    explicit DiskModule(QWidget* parent = nullptr);

    QString title() const override { return QStringLiteral("Discos y Particiones"); }
    QWidget* widget() override { return this; }

    void onEnter(InstallContext* context) override;
    bool isComplete() const override;
    bool validate(InstallContext* context, QString* errorMessage) override;

private slots:
    void scanBlockDevices();
    void onDiskSelectionChanged(int index);
    void onPartitionModeChanged();
    void onAutoOptionsChanged();
    void onBootloaderChanged();

    // Acciones del editor de particionamiento avanzado
    void onAdvancedSelectionChanged();
    void onCreatePartitionClicked();
    void onEditPartitionClicked();
    void onResizePartitionClicked();
    void onDeletePartitionClicked();
    void onNewPartitionTableClicked();
    void onResetAdvancedPlanClicked();

private:
    void setupUi();
    void detectKernelFilesystems();
    QVector<BlockDiskInfo> probeDisksWithLsblk() const;
    QVector<BlockDiskInfo> probeDisksFromSysfs() const;

    bool isDiskBlocked(const BlockDiskInfo& disk) const;
    void rebuildAutoPreview();
    void resetWorkingPartitionsFromDisk(const BlockDiskInfo& disk);
    void refreshAdvancedTable();
    void normalizeWorkingPartitionNumbers(const QString& diskPath);
    bool validateAdvancedPlan(QString* outReason) const;

    // Gestión de opciones y compatibilidad de Bootloader
    void configureBootloaderOptionsForFirmware();
    void updateBootloaderState();
    bool validateBootloader(QString* outReason, QString* outTargetDevice) const;
    QString selectedBootloaderId() const;

    static QString formatSize(qint64 bytes);
    static QString makePartitionPath(const QString& diskPath, int partNumber);
    static qint64 detectRecommendedSwapBytes(qint64 diskSizeBytes);

    InstallContext* m_context = nullptr;
    QVector<BlockDiskInfo> m_disks;
    QStringList m_kernelFilesystems;
    QStringList m_rootCapableFilesystems;

    // Estado de trabajo en modo avanzado
    QString m_workingTableType = QStringLiteral("gpt");
    QVector<WorkingPartitionItem> m_workingItems;
    QVector<PlannedPartition> m_autoPlannedParts;

    // UI Superior: Firmware, Disco y Selector de modo
    QLabel* m_firmwareBannerLabel = nullptr;
    QComboBox* m_diskCombo = nullptr;
    QPushButton* m_refreshDisksBtn = nullptr;
    QLabel* m_diskInfoLabel = nullptr;

    QButtonGroup* m_modeGroup = nullptr;
    QCheckBox* m_autoModeCheck = nullptr;
    QCheckBox* m_advancedModeCheck = nullptr;
    QStackedWidget* m_modeStack = nullptr;

    // Página 0: Particionamiento Automático
    QComboBox* m_autoFsCombo = nullptr;
    QCheckBox* m_autoSwapCheck = nullptr;
    QTableWidget* m_autoPreviewTable = nullptr;

    // Página 1: Particionamiento Avanzado
    QTableWidget* m_advTable = nullptr;
    QPushButton* m_btnNewPart = nullptr;
    QPushButton* m_btnEditPart = nullptr;
    QPushButton* m_btnResizePart = nullptr;
    QPushButton* m_btnDeletePart = nullptr;
    QPushButton* m_btnNewTable = nullptr;
    QPushButton* m_btnResetPlan = nullptr;
    QLabel* m_advValidationLabel = nullptr;

    // Tarjeta 3: Selección de Gestor de Arranque (GRUB 2 / ELILO / LILO)
    QButtonGroup* m_bootloaderGroup = nullptr;
    QRadioButton* m_grubRadio = nullptr;
    QRadioButton* m_eliloRadio = nullptr;
    QRadioButton* m_liloRadio = nullptr;
    QLabel* m_bootloaderTargetLabel = nullptr;
    QLabel* m_bootloaderStatusLabel = nullptr;
};
