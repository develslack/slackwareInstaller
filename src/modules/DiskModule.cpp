#include "DiskModule.h"

#include <QAbstractItemView>
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QRadioButton>
#include <QSet>
#include <QSlider>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <sys/utsname.h>
#include <unistd.h>

namespace {

constexpr qint64 kMiB = 1024LL * 1024LL;
constexpr qint64 kGiB = 1024LL * kMiB;
constexpr qint64 kMinPartitionBytes = 64LL * kMiB;
constexpr qint64 kMinInstallDiskBytes = 8LL * kGiB;

bool isPseudoFilesystem(const QString& fs) {
    static const QSet<QString> ignored = {
        QStringLiteral("sysfs"), QStringLiteral("rootfs"), QStringLiteral("ramfs"),
        QStringLiteral("bdev"), QStringLiteral("proc"), QStringLiteral("cpuset"),
        QStringLiteral("cgroup"), QStringLiteral("cgroup2"), QStringLiteral("tmpfs"),
        QStringLiteral("devtmpfs"), QStringLiteral("configfs"), QStringLiteral("debugfs"),
        QStringLiteral("tracefs"), QStringLiteral("securityfs"), QStringLiteral("sockfs"),
        QStringLiteral("bpf"), QStringLiteral("pipefs"), QStringLiteral("anon_inodefs"),
        QStringLiteral("devpts"), QStringLiteral("hugetlbfs"), QStringLiteral("mqueue"),
        QStringLiteral("pstore"), QStringLiteral("autofs"), QStringLiteral("efivarfs"),
        QStringLiteral("rpc_pipefs"), QStringLiteral("binfmt_misc"), QStringLiteral("overlay"),
        QStringLiteral("squashfs"), QStringLiteral("iso9660"), QStringLiteral("udf"),
        QStringLiteral("fuse"), QStringLiteral("fuseblk"), QStringLiteral("fusectl"),
        QStringLiteral("9p"), QStringLiteral("nfs"), QStringLiteral("nfs4"),
        QStringLiteral("cifs"), QStringLiteral("smb3"), QStringLiteral("ecryptfs")
    };
    return ignored.contains(fs) || fs.startsWith(QStringLiteral("fuse."));
}

bool isRootCapableFs(const QString& fs) {
    static const QSet<QString> nonRootFs = {
        QStringLiteral("vfat"), QStringLiteral("fat"), QStringLiteral("msdos"),
        QStringLiteral("exfat"), QStringLiteral("ntfs"), QStringLiteral("ntfs3"),
        QStringLiteral("swap"), QStringLiteral("minix"), QStringLiteral("hfs"),
        QStringLiteral("hfsplus"), QStringLiteral("affs"), QStringLiteral("befs"),
        QStringLiteral("bios_grub")
    };
    return !nonRootFs.contains(fs);
}

QString fsDescriptionLabel(const QString& fs) {
    if (fs == QStringLiteral("ext4")) {
        return QStringLiteral("ext4 (Estándar recomendado para Slackware)");
    }
    if (fs == QStringLiteral("ext3")) {
        return QStringLiteral("ext3 (Journaling clásico compatible)");
    }
    if (fs == QStringLiteral("ext2")) {
        return QStringLiteral("ext2 (Sin journaling, útil para /boot)");
    }
    if (fs == QStringLiteral("btrfs")) {
        return QStringLiteral("btrfs (Instantáneas, subvolúmenes y compresión)");
    }
    if (fs == QStringLiteral("xfs")) {
        return QStringLiteral("xfs (Alto rendimiento en archivos grandes)");
    }
    if (fs == QStringLiteral("reiserfs")) {
        return QStringLiteral("reiserfs (Clásico de Slackware para archivos pequeños)");
    }
    if (fs == QStringLiteral("jfs")) {
        return QStringLiteral("jfs (IBM Journaling File System)");
    }
    if (fs == QStringLiteral("f2fs")) {
        return QStringLiteral("f2fs (Optimizado para memorias Flash / NVMe / SSD)");
    }
    if (fs == QStringLiteral("vfat")) {
        return QStringLiteral("vfat / FAT32 (Requerido para partición EFI /boot/efi)");
    }
    if (fs == QStringLiteral("ntfs") || fs == QStringLiteral("ntfs3")) {
        return QStringLiteral("%1 (Partición Windows)").arg(fs);
    }
    if (fs == QStringLiteral("swap")) {
        return QStringLiteral("linux-swap (Área de intercambio)");
    }
    if (fs == QStringLiteral("bios_grub")) {
        return QStringLiteral("bios_grub (Partición de 2 MiB sin formato para GRUB en BIOS+GPT)");
    }
    return fs;
}

} // namespace

DiskModule::DiskModule(QWidget* parent)
    : QWidget(parent) {
    detectKernelFilesystems();
    setupUi();
}

void DiskModule::detectKernelFilesystems() {
    QSet<QString> foundFs;

    QFile procFs(QStringLiteral("/proc/filesystems"));
    if (procFs.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const QString content = QString::fromUtf8(procFs.readAll());
        for (const QString& rawLine : content.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
            const QString line = rawLine.trimmed();
            if (line.startsWith(QStringLiteral("nodev"))) {
                continue;
            }
            const QString fsName = line.section(QLatin1Char('\t'), -1).trimmed();
            if (!fsName.isEmpty() && !isPseudoFilesystem(fsName)) {
                foundFs.insert(fsName);
            }
        }
    }

    struct utsname uts {};
    if (::uname(&uts) == 0) {
        const QString kernelFsDir = QStringLiteral("/lib/modules/%1/kernel/fs")
                                        .arg(QString::fromLatin1(uts.release));
        QDir fsDir(kernelFsDir);
        if (fsDir.exists()) {
            const QStringList subdirs = fsDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
            for (const QString& dirName : subdirs) {
                if (dirName == QStringLiteral("nls") ||
                    dirName == QStringLiteral("lockd") ||
                    dirName == QStringLiteral("nfs_common") ||
                    dirName == QStringLiteral("fscache") ||
                    dirName == QStringLiteral("netfs") ||
                    dirName == QStringLiteral("quota")) {
                    continue;
                }
                if (!isPseudoFilesystem(dirName)) {
                    foundFs.insert(dirName);
                }
            }
        }
    }

    if (foundFs.isEmpty()) {
        foundFs = {
            QStringLiteral("ext4"), QStringLiteral("ext3"), QStringLiteral("ext2"),
            QStringLiteral("btrfs"), QStringLiteral("xfs"), QStringLiteral("reiserfs"),
            QStringLiteral("jfs"), QStringLiteral("f2fs"), QStringLiteral("vfat")
        };
    } else {
        foundFs.insert(QStringLiteral("vfat"));
    }

    const QStringList priorityOrder = {
        QStringLiteral("ext4"), QStringLiteral("btrfs"), QStringLiteral("xfs"),
        QStringLiteral("reiserfs"), QStringLiteral("ext3"), QStringLiteral("jfs"),
        QStringLiteral("f2fs"), QStringLiteral("ext2"), QStringLiteral("vfat"),
        QStringLiteral("ntfs3"), QStringLiteral("ntfs")
    };

    m_kernelFilesystems.clear();
    m_rootCapableFilesystems.clear();

    for (const QString& prio : priorityOrder) {
        if (foundFs.contains(prio)) {
            m_kernelFilesystems.append(prio);
            if (isRootCapableFs(prio)) {
                m_rootCapableFilesystems.append(prio);
            }
            foundFs.remove(prio);
        }
    }

    QStringList remaining = foundFs.values();
    remaining.sort();
    for (const QString& extra : remaining) {
        m_kernelFilesystems.append(extra);
        if (isRootCapableFs(extra)) {
            m_rootCapableFilesystems.append(extra);
        }
    }
}

void DiskModule::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(32, 22, 32, 18);
    mainLayout->setSpacing(14);

    auto* titleLabel = new QLabel(QStringLiteral("Almacenamiento, Particionado y Arranque"), this);
    titleLabel->setObjectName(QStringLiteral("pageTitle"));

    auto* subtitleLabel = new QLabel(
        QStringLiteral("Seleccione el disco destino, el esquema de particiones y el gestor de arranque (bootloader). "
                       "Ningún cambio se escribirá en el disco hasta la confirmación final."),
        this);
    subtitleLabel->setObjectName(QStringLiteral("pageSubtitle"));
    subtitleLabel->setWordWrap(true);

    mainLayout->addWidget(titleLabel);
    mainLayout->addWidget(subtitleLabel);

    // =========================================================================
    // Tarjeta 1: Firmware detectado, Disco destino y Selector de modo (Check)
    // =========================================================================
    auto* targetCard = new QFrame(this);
    targetCard->setObjectName(QStringLiteral("cardFrame"));
    auto* targetLayout = new QGridLayout(targetCard);
    targetLayout->setContentsMargins(20, 14, 20, 14);
    targetLayout->setHorizontalSpacing(14);
    targetLayout->setVerticalSpacing(8);

    auto* targetHeader = new QLabel(QStringLiteral("1. Unidad de Almacenamiento y Modo de Particionado"), targetCard);
    targetHeader->setObjectName(QStringLiteral("sectionHeader"));

    m_firmwareBannerLabel = new QLabel(targetCard);
    m_firmwareBannerLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    targetLayout->addWidget(targetHeader, 0, 0, 1, 2);
    targetLayout->addWidget(m_firmwareBannerLabel, 0, 2);

    targetLayout->addWidget(new QLabel(QStringLiteral("Disco físico:"), targetCard), 1, 0);
    m_diskCombo = new QComboBox(targetCard);
    m_refreshDisksBtn = new QPushButton(QStringLiteral("Reescanear"), targetCard);
    m_refreshDisksBtn->setObjectName(QStringLiteral("secondaryButton"));

    targetLayout->addWidget(m_diskCombo, 1, 1);
    targetLayout->addWidget(m_refreshDisksBtn, 1, 2);

    m_diskInfoLabel = new QLabel(QStringLiteral("Detectando unidades..."), targetCard);
    m_diskInfoLabel->setWordWrap(true);
    targetLayout->addWidget(m_diskInfoLabel, 2, 1, 1, 2);

    m_modeGroup = new QButtonGroup(this);
    m_modeGroup->setExclusive(true);

    m_autoModeCheck = new QCheckBox(
        QStringLiteral("Particionamiento Automático (Decide el sistema cuántas particiones crear y de qué tamaños)"),
        targetCard);
    m_advancedModeCheck = new QCheckBox(
        QStringLiteral("Particionamiento Avanzado (Decide el usuario cuántas particiones crear y qué tipo de sistemas de archivos crear)"),
        targetCard);

    m_autoModeCheck->setChecked(true);
    m_modeGroup->addButton(m_autoModeCheck, 0);
    m_modeGroup->addButton(m_advancedModeCheck, 1);

    targetLayout->addWidget(m_autoModeCheck, 3, 0, 1, 3);
    targetLayout->addWidget(m_advancedModeCheck, 4, 0, 1, 3);

    targetLayout->setColumnStretch(1, 1);
    mainLayout->addWidget(targetCard);

    // =========================================================================
    // Tarjeta 2: Esquema Automático vs Editor Avanzado de Particiones
    // =========================================================================
    auto* schemeCard = new QFrame(this);
    schemeCard->setObjectName(QStringLiteral("cardFrame"));
    auto* schemeLayout = new QVBoxLayout(schemeCard);
    schemeLayout->setContentsMargins(20, 14, 20, 14);
    schemeLayout->setSpacing(10);

    m_modeStack = new QStackedWidget(schemeCard);

    // --- Página 0: Particionamiento Automático ---
    auto* autoPage = new QWidget(m_modeStack);
    auto* autoLayout = new QVBoxLayout(autoPage);
    autoLayout->setContentsMargins(0, 0, 0, 0);
    autoLayout->setSpacing(10);

    auto* autoHeader = new QLabel(QStringLiteral("2. Esquema Automático Propuesto por el Instalador"), autoPage);
    autoHeader->setObjectName(QStringLiteral("sectionHeader"));
    autoLayout->addWidget(autoHeader);

    auto* autoOptsRow = new QHBoxLayout();
    autoOptsRow->addWidget(new QLabel(QStringLiteral("Sistema de archivos raíz (/):"), autoPage));

    m_autoFsCombo = new QComboBox(autoPage);
    for (const QString& fs : m_rootCapableFilesystems) {
        m_autoFsCombo->addItem(fsDescriptionLabel(fs), fs);
    }
    autoOptsRow->addWidget(m_autoFsCombo);

    autoOptsRow->addSpacing(20);
    m_autoSwapCheck = new QCheckBox(QStringLiteral("Crear partición de intercambio (Swap)"), autoPage);
    m_autoSwapCheck->setChecked(true);
    autoOptsRow->addWidget(m_autoSwapCheck);
    autoOptsRow->addStretch();
    autoLayout->addLayout(autoOptsRow);

    m_autoPreviewTable = new QTableWidget(0, 5, autoPage);
    m_autoPreviewTable->setHorizontalHeaderLabels({
        QStringLiteral("Partición"),
        QStringLiteral("Punto de montaje"),
        QStringLiteral("Tipo / Sistema de archivos"),
        QStringLiteral("Tamaño estimado"),
        QStringLiteral("Acción")
    });
    m_autoPreviewTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_autoPreviewTable->verticalHeader()->setVisible(false);
    m_autoPreviewTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_autoPreviewTable->setSelectionMode(QAbstractItemView::NoSelection);
    m_autoPreviewTable->setMinimumHeight(130);
    autoLayout->addWidget(m_autoPreviewTable);

    m_modeStack->addWidget(autoPage);

    // --- Página 1: Particionamiento Avanzado ---
    auto* advPage = new QWidget(m_modeStack);
    auto* advLayout = new QVBoxLayout(advPage);
    advLayout->setContentsMargins(0, 0, 0, 0);
    advLayout->setSpacing(8);

    auto* advHeaderRow = new QHBoxLayout();
    auto* advHeader = new QLabel(QStringLiteral("2. Tabla de Particiones y Operaciones Avanzadas"), advPage);
    advHeader->setObjectName(QStringLiteral("sectionHeader"));
    advHeaderRow->addWidget(advHeader);
    advHeaderRow->addStretch();
    advLayout->addLayout(advHeaderRow);

    m_advTable = new QTableWidget(0, 6, advPage);
    m_advTable->setHorizontalHeaderLabels({
        QStringLiteral("Dispositivo"),
        QStringLiteral("Tipo / Sistema de archivos"),
        QStringLiteral("Punto de montaje"),
        QStringLiteral("Tamaño"),
        QStringLiteral("Formatear"),
        QStringLiteral("Estado / Acción")
    });
    m_advTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_advTable->verticalHeader()->setVisible(false);
    m_advTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_advTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_advTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_advTable->setMinimumHeight(145);
    advLayout->addWidget(m_advTable);

    auto* toolbarRow = new QHBoxLayout();
    toolbarRow->setSpacing(8);

    m_btnNewPart = new QPushButton(QStringLiteral("+ Nueva partición"), advPage);
    m_btnNewPart->setObjectName(QStringLiteral("primaryButton"));

    m_btnEditPart = new QPushButton(QStringLiteral("Editar / Montaje"), advPage);
    m_btnEditPart->setObjectName(QStringLiteral("secondaryButton"));

    m_btnResizePart = new QPushButton(QStringLiteral("Redimensionar"), advPage);
    m_btnResizePart->setObjectName(QStringLiteral("secondaryButton"));

    m_btnDeletePart = new QPushButton(QStringLiteral("Eliminar"), advPage);
    m_btnDeletePart->setObjectName(QStringLiteral("secondaryButton"));

    m_btnNewTable = new QPushButton(QStringLiteral("Nueva tabla (GPT/MBR)"), advPage);
    m_btnNewTable->setObjectName(QStringLiteral("secondaryButton"));

    m_btnResetPlan = new QPushButton(QStringLiteral("Restablecer"), advPage);
    m_btnResetPlan->setObjectName(QStringLiteral("secondaryButton"));

    toolbarRow->addWidget(m_btnNewPart);
    toolbarRow->addWidget(m_btnEditPart);
    toolbarRow->addWidget(m_btnResizePart);
    toolbarRow->addWidget(m_btnDeletePart);
    toolbarRow->addStretch();
    toolbarRow->addWidget(m_btnNewTable);
    toolbarRow->addWidget(m_btnResetPlan);
    advLayout->addLayout(toolbarRow);

    m_advValidationLabel = new QLabel(advPage);
    m_advValidationLabel->setWordWrap(true);
    advLayout->addWidget(m_advValidationLabel);

    m_modeStack->addWidget(advPage);

    schemeLayout->addWidget(m_modeStack);
    mainLayout->addWidget(schemeCard);

    // =========================================================================
    // Tarjeta 3: Selección del Gestor de Arranque (Bootloader)
    // =========================================================================
    auto* bootCard = new QFrame(this);
    bootCard->setObjectName(QStringLiteral("cardFrame"));
    auto* bootLayout = new QVBoxLayout(bootCard);
    bootLayout->setContentsMargins(20, 14, 20, 14);
    bootLayout->setSpacing(8);

    auto* bootHeaderRow = new QHBoxLayout();
    auto* bootHeader = new QLabel(QStringLiteral("3. Gestor de Arranque del Sistema (Bootloader)"), bootCard);
    bootHeader->setObjectName(QStringLiteral("sectionHeader"));

    m_bootloaderTargetLabel = new QLabel(bootCard);
    m_bootloaderTargetLabel->setStyleSheet(QStringLiteral("color: #334155; font-weight: 600;"));

    bootHeaderRow->addWidget(bootHeader);
    bootHeaderRow->addStretch();
    bootHeaderRow->addWidget(m_bootloaderTargetLabel);
    bootLayout->addLayout(bootHeaderRow);

    m_bootloaderGroup = new QButtonGroup(this);

    m_grubRadio = new QRadioButton(
        QStringLiteral("GRUB 2 (Recomendado — Incluido de serie en Slackware; soporta UEFI y BIOS/MBR con cualquier sistema de archivos)"),
        bootCard);
    m_eliloRadio = new QRadioButton(
        QStringLiteral("ELILO (EFI Linux Loader clásico de Slackware — Solo para sistemas UEFI con partición /boot/efi)"),
        bootCard);
    m_liloRadio = new QRadioButton(
        QStringLiteral("LILO (Linux Loader tradicional en MBR — Solo para arranque Legacy BIOS/MBR)"),
        bootCard);

    m_grubRadio->setChecked(true);
    m_bootloaderGroup->addButton(m_grubRadio, 0);
    m_bootloaderGroup->addButton(m_eliloRadio, 1);
    m_bootloaderGroup->addButton(m_liloRadio, 2);

    bootLayout->addWidget(m_grubRadio);
    bootLayout->addWidget(m_eliloRadio);
    bootLayout->addWidget(m_liloRadio);

    m_bootloaderStatusLabel = new QLabel(bootCard);
    m_bootloaderStatusLabel->setWordWrap(true);
    bootLayout->addWidget(m_bootloaderStatusLabel);

    mainLayout->addWidget(bootCard);
    mainLayout->addStretch();

    // Conexiones
    connect(m_refreshDisksBtn, &QPushButton::clicked, this, &DiskModule::scanBlockDevices);
    connect(m_diskCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &DiskModule::onDiskSelectionChanged);
    connect(m_modeGroup, QOverload<int>::of(&QButtonGroup::buttonClicked),
            this, [this](int) { onPartitionModeChanged(); });

    connect(m_autoFsCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) { onAutoOptionsChanged(); });
    connect(m_autoSwapCheck, &QCheckBox::toggled, this, [this](bool) { onAutoOptionsChanged(); });

    connect(m_bootloaderGroup, QOverload<int>::of(&QButtonGroup::buttonClicked),
            this, [this](int) { onBootloaderChanged(); });

    connect(m_advTable, &QTableWidget::itemSelectionChanged,
            this, &DiskModule::onAdvancedSelectionChanged);
    connect(m_advTable, &QTableWidget::cellDoubleClicked,
            this, [this](int row, int) {
                if (row >= 0 && row < m_workingItems.size()) {
                    if (m_workingItems[row].isFreeSpace) {
                        onCreatePartitionClicked();
                    } else if (m_workingItems[row].action != QStringLiteral("delete")) {
                        onEditPartitionClicked();
                    }
                }
            });

    connect(m_btnNewPart, &QPushButton::clicked, this, &DiskModule::onCreatePartitionClicked);
    connect(m_btnEditPart, &QPushButton::clicked, this, &DiskModule::onEditPartitionClicked);
    connect(m_btnResizePart, &QPushButton::clicked, this, &DiskModule::onResizePartitionClicked);
    connect(m_btnDeletePart, &QPushButton::clicked, this, &DiskModule::onDeletePartitionClicked);
    connect(m_btnNewTable, &QPushButton::clicked, this, &DiskModule::onNewPartitionTableClicked);
    connect(m_btnResetPlan, &QPushButton::clicked, this, &DiskModule::onResetAdvancedPlanClicked);
}

bool DiskModule::isDiskBlocked(const BlockDiskInfo& disk) const {
    if (::geteuid() != 0) {
        return false;
    }
    return disk.isHostSystemDisk;
}

void DiskModule::configureBootloaderOptionsForFirmware() {
    const bool isUefi = m_context ? m_context->isUefi : false;

    m_grubRadio->setEnabled(true);
    m_eliloRadio->setEnabled(isUefi);
    m_liloRadio->setEnabled(!isUefi);

    if (isUefi && m_liloRadio->isChecked()) {
        m_grubRadio->setChecked(true);
    } else if (!isUefi && m_eliloRadio->isChecked()) {
        m_grubRadio->setChecked(true);
    }
}

void DiskModule::onEnter(InstallContext* context) {
    m_context = context;

    const bool isUefi = m_context ? m_context->isUefi : false;
    m_workingTableType = isUefi ? QStringLiteral("gpt") : QStringLiteral("msdos");

    if (isUefi) {
        m_firmwareBannerLabel->setText(
            QStringLiteral("Firmware: UEFI (Tabla GPT | Requiere /boot/efi FAT32)"));
        m_firmwareBannerLabel->setStyleSheet(QStringLiteral("color: #1d4ed8; font-weight: bold;"));
    } else {
        m_firmwareBannerLabel->setText(
            QStringLiteral("Firmware: Legacy Boot / BIOS (Tabla MBR)"));
        m_firmwareBannerLabel->setStyleSheet(QStringLiteral("color: #0f766e; font-weight: bold;"));
    }

    configureBootloaderOptionsForFirmware();
    scanBlockDevices();

    if (m_context) {
        if (!m_context->targetDisk.isEmpty()) {
            const int idx = m_diskCombo->findData(m_context->targetDisk);
            if (idx >= 0) {
                m_diskCombo->setCurrentIndex(idx);
            }
        }
        m_autoModeCheck->setChecked(m_context->autoPartition);
        m_advancedModeCheck->setChecked(!m_context->autoPartition);
        m_autoSwapCheck->setChecked(m_context->createSwap);

        const int fsIdx = m_autoFsCombo->findData(m_context->rootFilesystem);
        if (fsIdx >= 0) {
            m_autoFsCombo->setCurrentIndex(fsIdx);
        }

        if (m_context->bootloader == QStringLiteral("elilo") && isUefi) {
            m_eliloRadio->setChecked(true);
        } else if (m_context->bootloader == QStringLiteral("lilo") && !isUefi) {
            m_liloRadio->setChecked(true);
        } else {
            m_grubRadio->setChecked(true);
        }
    }

    onPartitionModeChanged();
}

void DiskModule::scanBlockDevices() {
    const QString prevDisk = m_diskCombo->currentData().toString();
    m_disks = probeDisksWithLsblk();
    if (m_disks.isEmpty()) {
        m_disks = probeDisksFromSysfs();
    }

    m_diskCombo->blockSignals(true);
    m_diskCombo->clear();

    int firstSafeIndex = -1;
    for (int i = 0; i < m_disks.size(); ++i) {
        const BlockDiskInfo& d = m_disks[i];
        QString label = QStringLiteral("%1 — %2 (%3)")
                            .arg(d.path,
                                 d.model.isEmpty() ? QStringLiteral("Unidad de bloque") : d.model,
                                 formatSize(d.sizeBytes));
        if (d.isHostSystemDisk) {
            label.append(QStringLiteral(" [Sistema anfitrión en uso]"));
        }
        m_diskCombo->addItem(label, d.path);

        if (!d.isHostSystemDisk && firstSafeIndex == -1) {
            firstSafeIndex = i;
        }
    }

    if (m_disks.isEmpty()) {
        m_diskCombo->addItem(QStringLiteral("No se detectaron discos disponibles"), QString());
    } else {
        const int prevIdx = m_diskCombo->findData(prevDisk);
        if (prevIdx >= 0) {
            m_diskCombo->setCurrentIndex(prevIdx);
        } else if (firstSafeIndex >= 0) {
            m_diskCombo->setCurrentIndex(firstSafeIndex);
        }
    }

    m_diskCombo->blockSignals(false);
    onDiskSelectionChanged(m_diskCombo->currentIndex());
}

QVector<BlockDiskInfo> DiskModule::probeDisksWithLsblk() const {
    QVector<BlockDiskInfo> result;

    QProcess proc;
    proc.start(QStringLiteral("lsblk"),
               {QStringLiteral("-J"), QStringLiteral("-b"),
                QStringLiteral("-o"), QStringLiteral("NAME,PATH,SIZE,MODEL,TRAN,PTTYPE,TYPE,FSTYPE,MOUNTPOINT")});
    if (!proc.waitForFinished(3000) || proc.exitCode() != 0) {
        return result;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(proc.readAllStandardOutput());
    if (!doc.isObject()) {
        return result;
    }

    const QJsonArray blockDevices = doc.object().value(QStringLiteral("blockdevices")).toArray();
    for (const QJsonValue& val : blockDevices) {
        const QJsonObject obj = val.toObject();
        const QString type = obj.value(QStringLiteral("type")).toString();
        const QString name = obj.value(QStringLiteral("name")).toString();

        if (type != QStringLiteral("disk") ||
            name.startsWith(QStringLiteral("loop")) ||
            name.startsWith(QStringLiteral("ram")) ||
            name.startsWith(QStringLiteral("zram")) ||
            name.startsWith(QStringLiteral("sr"))) {
            continue;
        }

        BlockDiskInfo disk;
        disk.name = name;
        disk.path = obj.value(QStringLiteral("path")).toString();
        if (disk.path.isEmpty()) {
            disk.path = QStringLiteral("/dev/") + name;
        }
        disk.sizeBytes = obj.value(QStringLiteral("size")).toVariant().toLongLong();
        disk.model = obj.value(QStringLiteral("model")).toString().trimmed();
        disk.transport = obj.value(QStringLiteral("tran")).toString().trimmed();
        disk.tableType = obj.value(QStringLiteral("pttype")).toString().trimmed();

        const QString rootMount = obj.value(QStringLiteral("mountpoint")).toString();
        if (rootMount == QStringLiteral("/")) {
            disk.isHostSystemDisk = true;
        }

        const QJsonArray children = obj.value(QStringLiteral("children")).toArray();
        for (const QJsonValue& childVal : children) {
            const QJsonObject cObj = childVal.toObject();
            if (cObj.value(QStringLiteral("type")).toString() != QStringLiteral("part")) {
                continue;
            }
            PartitionEntry part;
            part.name = cObj.value(QStringLiteral("name")).toString();
            part.path = cObj.value(QStringLiteral("path")).toString();
            if (part.path.isEmpty()) {
                part.path = QStringLiteral("/dev/") + part.name;
            }
            part.sizeBytes = cObj.value(QStringLiteral("size")).toVariant().toLongLong();
            part.fsType = cObj.value(QStringLiteral("fstype")).toString();
            part.mountPoint = cObj.value(QStringLiteral("mountpoint")).toString();

            if (part.mountPoint == QStringLiteral("/") ||
                part.mountPoint == QStringLiteral("/boot") ||
                part.mountPoint == QStringLiteral("/home")) {
                disk.isHostSystemDisk = true;
            }
            disk.partitions.append(part);
        }

        result.append(disk);
    }

    return result;
}

QVector<BlockDiskInfo> DiskModule::probeDisksFromSysfs() const {
    QVector<BlockDiskInfo> result;
    QDir blockDir(QStringLiteral("/sys/block"));
    const QStringList entries = blockDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);

    for (const QString& dev : entries) {
        if (dev.startsWith(QStringLiteral("loop")) ||
            dev.startsWith(QStringLiteral("ram")) ||
            dev.startsWith(QStringLiteral("zram")) ||
            dev.startsWith(QStringLiteral("sr"))) {
            continue;
        }

        BlockDiskInfo disk;
        disk.name = dev;
        disk.path = QStringLiteral("/dev/") + dev;

        QFile sizeFile(blockDir.filePath(dev + QStringLiteral("/size")));
        if (sizeFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
            const qint64 sectors = QString::fromUtf8(sizeFile.readAll()).trimmed().toLongLong();
            disk.sizeBytes = sectors * 512LL;
        }

        QFile modelFile(blockDir.filePath(dev + QStringLiteral("/device/model")));
        if (modelFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
            disk.model = QString::fromUtf8(modelFile.readAll()).trimmed();
        }

        result.append(disk);
    }

    return result;
}

void DiskModule::onDiskSelectionChanged(int index) {
    if (index < 0 || index >= m_disks.size()) {
        m_diskInfoLabel->setText(QStringLiteral("No hay ninguna unidad seleccionada."));
        m_autoPreviewTable->setRowCount(0);
        m_advTable->setRowCount(0);
        m_workingItems.clear();
        updateBootloaderState();
        notifyStateChanged();
        return;
    }

    const BlockDiskInfo& disk = m_disks[index];
    if (isDiskBlocked(disk)) {
        m_diskInfoLabel->setText(
            QStringLiteral("BLOQUEADO: %1 contiene particiones del sistema anfitrión montadas actualmente. "
                           "Seleccione otro disco libre para evitar pérdida de datos.")
                .arg(disk.path));
        m_diskInfoLabel->setStyleSheet(QStringLiteral("color: #b91c1c; font-weight: 600;"));
    } else if (disk.isHostSystemDisk) {
        m_diskInfoLabel->setText(
            QStringLiteral("Modo vista previa (sin root): %1 es el disco anfitrión, pero se permite simular el particionado sin aplicar cambios reales.")
                .arg(disk.path));
        m_diskInfoLabel->setStyleSheet(QStringLiteral("color: #1d4ed8; font-weight: 600;"));
    } else {
        const QString ptLabel = disk.tableType.isEmpty()
                                    ? QStringLiteral("sin tabla")
                                    : disk.tableType.toUpper();
        m_diskInfoLabel->setText(
            QStringLiteral("Unidad %1 lista | Capacidad: %2 | Bus: %3 | Tabla actual: %4 | Particiones: %5")
                .arg(disk.path,
                     formatSize(disk.sizeBytes),
                     disk.transport.isEmpty() ? QStringLiteral("estándar") : disk.transport.toUpper(),
                     ptLabel)
                .arg(disk.partitions.size()));
        m_diskInfoLabel->setStyleSheet(QStringLiteral("color: #15803d; font-weight: 600;"));
    }

    rebuildAutoPreview();
    resetWorkingPartitionsFromDisk(disk);
    updateBootloaderState();
    notifyStateChanged();
}

void DiskModule::onPartitionModeChanged() {
    const bool isAuto = m_autoModeCheck->isChecked();
    m_modeStack->setCurrentIndex(isAuto ? 0 : 1);
    updateBootloaderState();
    notifyStateChanged();
}

void DiskModule::onAutoOptionsChanged() {
    rebuildAutoPreview();
    updateBootloaderState();
    notifyStateChanged();
}

void DiskModule::onBootloaderChanged() {
    updateBootloaderState();
    notifyStateChanged();
}

QString DiskModule::selectedBootloaderId() const {
    if (m_eliloRadio && m_eliloRadio->isChecked() && m_eliloRadio->isEnabled()) {
        return QStringLiteral("elilo");
    }
    if (m_liloRadio && m_liloRadio->isChecked() && m_liloRadio->isEnabled()) {
        return QStringLiteral("lilo");
    }
    return QStringLiteral("grub");
}

bool DiskModule::validateBootloader(QString* outReason, QString* outTargetDevice) const {
    const int idx = m_diskCombo->currentIndex();
    if (idx < 0 || idx >= m_disks.size()) {
        if (outReason) {
            *outReason = QStringLiteral("Seleccione un disco destino para configurar el gestor de arranque.");
        }
        return false;
    }

    const BlockDiskInfo& disk = m_disks[idx];
    const bool isUefi = m_context ? m_context->isUefi : false;
    const QString bl = selectedBootloaderId();
    const bool isAuto = m_autoModeCheck->isChecked();

    // Determinar partición EFI, /boot separada y partición raíz '/' según el modo activo
    QString efiDev;
    QString bootFs;
    QString rootFs;

    if (isAuto) {
        for (const PlannedPartition& p : m_autoPlannedParts) {
            if (p.mountPoint == QStringLiteral("/boot/efi")) {
                efiDev = p.devicePath;
            } else if (p.mountPoint == QStringLiteral("/boot")) {
                bootFs = p.fsType;
            } else if (p.mountPoint == QStringLiteral("/")) {
                rootFs = p.fsType;
            }
        }
    } else {
        for (const WorkingPartitionItem& it : m_workingItems) {
            if (it.isFreeSpace || it.action == QStringLiteral("delete")) {
                continue;
            }
            if (it.mountPoint == QStringLiteral("/boot/efi") && it.fsType == QStringLiteral("vfat")) {
                efiDev = it.devicePath;
            } else if (it.mountPoint == QStringLiteral("/boot")) {
                bootFs = it.fsType;
            } else if (it.mountPoint == QStringLiteral("/")) {
                rootFs = it.fsType;
            }
        }
    }

    if (isUefi) {
        if (efiDev.isEmpty()) {
            if (outTargetDevice) {
                *outTargetDevice = QStringLiteral("Partición EFI (/boot/efi) pendiente");
            }
            if (outReason) {
                *outReason = QStringLiteral("Asigne una partición EFI (/boot/efi en formato vfat) para instalar %1.")
                                 .arg(bl.toUpper());
            }
            return false;
        }
        if (outTargetDevice) {
            *outTargetDevice = QStringLiteral("%1 (/boot/efi)").arg(efiDev);
        }
        if (outReason) {
            *outReason = (bl == QStringLiteral("elilo"))
                             ? QStringLiteral("ELILO copiará el kernel e initrd en %1/EFI/Slackware/ y registrará la entrada UEFI.").arg(efiDev)
                             : QStringLiteral("GRUB 2 (UEFI) se instalará en %1 y generará /boot/grub/grub.cfg.").arg(efiDev);
        }
        return true;
    }

    // Legacy BIOS / MBR
    if (outTargetDevice) {
        *outTargetDevice = QStringLiteral("%1 (MBR)").arg(disk.path);
    }

    if (bl == QStringLiteral("lilo")) {
        const QString effectiveBootFs = bootFs.isEmpty() ? rootFs : bootFs;
        if (effectiveBootFs == QStringLiteral("btrfs") ||
            effectiveBootFs == QStringLiteral("xfs") ||
            effectiveBootFs == QStringLiteral("f2fs")) {
            if (outReason) {
                *outReason = QStringLiteral("LILO no soporta arrancar directamente desde '%1'. Elija GRUB 2 o cree una partición /boot separada en ext4.")
                                 .arg(effectiveBootFs);
            }
            return false;
        }
    }

    if (!isAuto && m_workingTableType == QStringLiteral("gpt") && bl == QStringLiteral("grub")) {
        bool hasBiosGrub = false;
        for (const WorkingPartitionItem& it : m_workingItems) {
            if (!it.isFreeSpace && it.action != QStringLiteral("delete") && it.fsType == QStringLiteral("bios_grub")) {
                hasBiosGrub = true;
                break;
            }
        }
        if (!hasBiosGrub) {
            if (outReason) {
                *outReason = QStringLiteral("En modo BIOS con tabla GPT, GRUB 2 requiere una partición 'bios_grub' de 2 MiB sin formato.");
            }
            return false;
        }
    }

    if (outReason) {
        *outReason = (bl == QStringLiteral("lilo"))
                         ? QStringLiteral("LILO escribirá el sector de arranque en el MBR de %1 (/etc/lilo.conf).").arg(disk.path)
                         : QStringLiteral("GRUB 2 se instalará en el MBR de %1 y detectará todos los sistemas operativos.").arg(disk.path);
    }
    return true;
}

void DiskModule::updateBootloaderState() {
    QString reason;
    QString targetDev;
    const bool ok = validateBootloader(&reason, &targetDev);

    m_bootloaderTargetLabel->setText(
        targetDev.isEmpty() ? QString() : QStringLiteral("Destino: %1").arg(targetDev));
    m_bootloaderStatusLabel->setText(reason);
    m_bootloaderStatusLabel->setStyleSheet(
        ok ? QStringLiteral("color: #15803d; font-weight: 600;")
           : QStringLiteral("color: #b45309; font-weight: 600;"));
}

void DiskModule::rebuildAutoPreview() {
    m_autoPreviewTable->setRowCount(0);
    m_autoPlannedParts.clear();

    const int idx = m_diskCombo->currentIndex();
    if (idx < 0 || idx >= m_disks.size()) {
        return;
    }

    const BlockDiskInfo& disk = m_disks[idx];
    const bool isUefi = m_context ? m_context->isUefi : false;
    const bool withSwap = m_autoSwapCheck->isChecked();
    const QString rootFs = m_autoFsCombo->currentData().toString();

    int partNum = 1;
    qint64 remainingBytes = disk.sizeBytes;

    if (isUefi) {
        const qint64 efiBytes = 512LL * kMiB;
        m_autoPlannedParts.append({
            makePartitionPath(disk.path, partNum++),
            QStringLiteral("create"),
            QStringLiteral("vfat"),
            QStringLiteral("/boot/efi"),
            efiBytes,
            true
        });
        remainingBytes -= efiBytes;
    }

    if (withSwap) {
        const qint64 swapBytes = detectRecommendedSwapBytes(disk.sizeBytes);
        m_autoPlannedParts.append({
            makePartitionPath(disk.path, partNum++),
            QStringLiteral("create"),
            QStringLiteral("swap"),
            QStringLiteral("[swap]"),
            swapBytes,
            true
        });
        remainingBytes -= swapBytes;
    }

    if (remainingBytes < 0) {
        remainingBytes = 0;
    }

    m_autoPlannedParts.append({
        makePartitionPath(disk.path, partNum++),
        QStringLiteral("create"),
        rootFs,
        QStringLiteral("/"),
        remainingBytes,
        true
    });

    m_autoPreviewTable->setRowCount(m_autoPlannedParts.size());
    for (int r = 0; r < m_autoPlannedParts.size(); ++r) {
        const PlannedPartition& p = m_autoPlannedParts[r];
        const QString fsLabel = (p.fsType == QStringLiteral("vfat"))
                                    ? QStringLiteral("FAT32 (EFI System Partition)")
                                    : (p.fsType == QStringLiteral("swap")
                                           ? QStringLiteral("Linux Swap")
                                           : p.fsType);
        const QString actionLabel = (p.fsType == QStringLiteral("swap"))
                                        ? QStringLiteral("Crear y activar")
                                        : QStringLiteral("Crear y formatear");

        m_autoPreviewTable->setItem(r, 0, new QTableWidgetItem(p.devicePath));
        m_autoPreviewTable->setItem(r, 1, new QTableWidgetItem(p.mountPoint));
        m_autoPreviewTable->setItem(r, 2, new QTableWidgetItem(fsLabel));
        m_autoPreviewTable->setItem(r, 3, new QTableWidgetItem(formatSize(p.sizeBytes)));
        m_autoPreviewTable->setItem(r, 4, new QTableWidgetItem(actionLabel));
    }
}

void DiskModule::resetWorkingPartitionsFromDisk(const BlockDiskInfo& disk) {
    m_workingItems.clear();
    const bool isUefi = m_context ? m_context->isUefi : false;
    m_workingTableType = !disk.tableType.isEmpty()
                             ? disk.tableType
                             : (isUefi ? QStringLiteral("gpt") : QStringLiteral("msdos"));

    qint64 usedBytes = 0;
    for (int i = 0; i < disk.partitions.size(); ++i) {
        const PartitionEntry& p = disk.partitions[i];
        WorkingPartitionItem item;
        item.isFreeSpace = false;
        item.partNumber = i + 1;
        item.devicePath = p.path;
        item.sizeBytes = p.sizeBytes;
        item.fsType = p.fsType.isEmpty() ? QStringLiteral("ext4") : p.fsType;
        item.mountPoint = (p.fsType == QStringLiteral("swap")) ? QStringLiteral("[swap]") : QString();
        item.action = QStringLiteral("keep");
        item.format = false;
        item.isPreexisting = true;

        if (isUefi && p.fsType == QStringLiteral("vfat") && p.sizeBytes <= 1024LL * kMiB) {
            item.mountPoint = QStringLiteral("/boot/efi");
        }

        m_workingItems.append(item);
        usedBytes += p.sizeBytes;
    }

    const qint64 freeBytes = disk.sizeBytes - usedBytes;
    if (freeBytes >= kMinPartitionBytes) {
        WorkingPartitionItem freeItem;
        freeItem.isFreeSpace = true;
        freeItem.devicePath = QStringLiteral("Espacio libre / Sin asignar");
        freeItem.sizeBytes = freeBytes;
        freeItem.action = QStringLiteral("free");
        m_workingItems.append(freeItem);
    }

    normalizeWorkingPartitionNumbers(disk.path);
    refreshAdvancedTable();
}

void DiskModule::normalizeWorkingPartitionNumbers(const QString& diskPath) {
    QVector<WorkingPartitionItem> merged;
    for (const WorkingPartitionItem& item : m_workingItems) {
        if (item.sizeBytes <= 0) {
            continue;
        }
        if (item.isFreeSpace && !merged.isEmpty() && merged.last().isFreeSpace) {
            merged.last().sizeBytes += item.sizeBytes;
        } else {
            merged.append(item);
        }
    }
    m_workingItems = merged;

    int nextNum = 1;
    for (WorkingPartitionItem& item : m_workingItems) {
        if (item.isFreeSpace) {
            item.partNumber = 0;
            item.devicePath = QStringLiteral("Espacio libre / Sin asignar");
        } else if (item.action == QStringLiteral("delete")) {
            // Mantiene el nombre físico para referencia de borrado
        } else {
            item.partNumber = nextNum;
            item.devicePath = makePartitionPath(diskPath, nextNum);
            nextNum++;
        }
    }
}

void DiskModule::refreshAdvancedTable() {
    const int prevRow = m_advTable->currentRow();
    m_advTable->setRowCount(m_workingItems.size());

    for (int r = 0; r < m_workingItems.size(); ++r) {
        const WorkingPartitionItem& item = m_workingItems[r];

        QString actionText;
        QColor rowBg(Qt::white);

        if (item.isFreeSpace) {
            actionText = QStringLiteral("Disponible para crear");
            rowBg = QColor(QStringLiteral("#f8fafc"));
        } else if (item.action == QStringLiteral("create")) {
            actionText = QStringLiteral("Crear nueva");
            rowBg = QColor(QStringLiteral("#eff6ff"));
        } else if (item.action == QStringLiteral("format")) {
            actionText = QStringLiteral("Formatear");
            rowBg = QColor(QStringLiteral("#fefce8"));
        } else if (item.action == QStringLiteral("resize")) {
            actionText = item.format ? QStringLiteral("Redimensionar y formatear")
                                     : QStringLiteral("Redimensionar");
            rowBg = QColor(QStringLiteral("#f0fdf4"));
        } else if (item.action == QStringLiteral("delete")) {
            actionText = QStringLiteral("MARCADA PARA ELIMINAR");
            rowBg = QColor(QStringLiteral("#fef2f2"));
        } else {
            actionText = QStringLiteral("Conservar existente");
        }

        auto* c0 = new QTableWidgetItem(item.devicePath);
        auto* c1 = new QTableWidgetItem(item.isFreeSpace ? QStringLiteral("-") : item.fsType);
        auto* c2 = new QTableWidgetItem(item.mountPoint.isEmpty() ? QStringLiteral("-") : item.mountPoint);
        auto* c3 = new QTableWidgetItem(formatSize(item.sizeBytes));
        auto* c4 = new QTableWidgetItem(item.isFreeSpace ? QStringLiteral("-")
                                                         : (item.format ? QStringLiteral("Sí") : QStringLiteral("No")));
        auto* c5 = new QTableWidgetItem(actionText);

        for (QTableWidgetItem* cell : {c0, c1, c2, c3, c4, c5}) {
            cell->setBackground(rowBg);
            if (item.action == QStringLiteral("delete")) {
                cell->setForeground(QColor(QStringLiteral("#b91c1c")));
            } else if (item.isFreeSpace) {
                cell->setForeground(QColor(QStringLiteral("#64748b")));
            }
        }

        m_advTable->setItem(r, 0, c0);
        m_advTable->setItem(r, 1, c1);
        m_advTable->setItem(r, 2, c2);
        m_advTable->setItem(r, 3, c3);
        m_advTable->setItem(r, 4, c4);
        m_advTable->setItem(r, 5, c5);
    }

    if (prevRow >= 0 && prevRow < m_advTable->rowCount()) {
        m_advTable->selectRow(prevRow);
    } else if (m_advTable->rowCount() > 0) {
        m_advTable->selectRow(0);
    }

    const int diskIdx = m_diskCombo->currentIndex();
    const bool blocked = (diskIdx >= 0 && diskIdx < m_disks.size() && isDiskBlocked(m_disks[diskIdx]));

    QString reason;
    if (blocked) {
        m_advValidationLabel->setText(
            QStringLiteral("Disco anfitrión bloqueado en modo root. Seleccione otro disco libre."));
        m_advValidationLabel->setStyleSheet(QStringLiteral("color: #b91c1c; font-weight: 600;"));
    } else if (validateAdvancedPlan(&reason)) {
        m_advValidationLabel->setText(
            QStringLiteral("Tabla de particiones válida (%1).")
                .arg(m_workingTableType.toUpper()));
        m_advValidationLabel->setStyleSheet(QStringLiteral("color: #15803d; font-weight: 600;"));
    } else {
        m_advValidationLabel->setText(reason);
        m_advValidationLabel->setStyleSheet(QStringLiteral("color: #b45309; font-weight: 600;"));
    }

    updateBootloaderState();
    onAdvancedSelectionChanged();
    notifyStateChanged();
}

void DiskModule::onAdvancedSelectionChanged() {
    const int diskIdx = m_diskCombo->currentIndex();
    const bool validDisk = (diskIdx >= 0 && diskIdx < m_disks.size() && !isDiskBlocked(m_disks[diskIdx]));

    const int row = m_advTable->currentRow();
    if (!validDisk || row < 0 || row >= m_workingItems.size()) {
        m_btnNewPart->setEnabled(false);
        m_btnEditPart->setEnabled(false);
        m_btnResizePart->setEnabled(false);
        m_btnDeletePart->setEnabled(false);
        m_btnNewTable->setEnabled(validDisk);
        m_btnResetPlan->setEnabled(validDisk);
        return;
    }

    const WorkingPartitionItem& item = m_workingItems[row];
    const bool isDeleted = (item.action == QStringLiteral("delete"));

    m_btnNewPart->setEnabled(item.isFreeSpace && item.sizeBytes >= kMinPartitionBytes);
    m_btnEditPart->setEnabled(!item.isFreeSpace && !isDeleted);
    m_btnResizePart->setEnabled(!item.isFreeSpace && !isDeleted);
    m_btnDeletePart->setEnabled(!item.isFreeSpace && !isDeleted);
    m_btnNewTable->setEnabled(true);
    m_btnResetPlan->setEnabled(true);
}

void DiskModule::onCreatePartitionClicked() {
    const int diskIdx = m_diskCombo->currentIndex();
    const int row = m_advTable->currentRow();
    if (diskIdx < 0 || diskIdx >= m_disks.size() || row < 0 || row >= m_workingItems.size()) {
        return;
    }

    WorkingPartitionItem& freeItem = m_workingItems[row];
    if (!freeItem.isFreeSpace || freeItem.sizeBytes < kMinPartitionBytes) {
        return;
    }

    const int maxMiB = static_cast<int>(freeItem.sizeBytes / kMiB);
    const int minMiB = 2; // Permite crear particiones bios_grub de 2 MiB si se requiere

    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Crear Nueva Partición"));
    dlg.setMinimumWidth(440);

    auto* form = new QFormLayout(&dlg);
    form->setSpacing(12);

    auto* sizeSpin = new QSpinBox(&dlg);
    sizeSpin->setRange(minMiB, maxMiB);
    sizeSpin->setValue(maxMiB);
    sizeSpin->setSuffix(QStringLiteral(" MiB"));

    auto* sizeSlider = new QSlider(Qt::Horizontal, &dlg);
    sizeSlider->setRange(minMiB, maxMiB);
    sizeSlider->setValue(maxMiB);

    connect(sizeSpin, QOverload<int>::of(&QSpinBox::valueChanged), sizeSlider, &QSlider::setValue);
    connect(sizeSlider, &QSlider::valueChanged, sizeSpin, &QSpinBox::setValue);

    auto* fsCombo = new QComboBox(&dlg);
    for (const QString& fs : m_kernelFilesystems) {
        fsCombo->addItem(fsDescriptionLabel(fs), fs);
    }
    fsCombo->addItem(fsDescriptionLabel(QStringLiteral("swap")), QStringLiteral("swap"));
    fsCombo->addItem(fsDescriptionLabel(QStringLiteral("bios_grub")), QStringLiteral("bios_grub"));

    auto* mountCombo = new QComboBox(&dlg);
    mountCombo->setEditable(true);
    mountCombo->addItems({
        QStringLiteral("/"),
        QStringLiteral("/boot/efi"),
        QStringLiteral("/boot"),
        QStringLiteral("/home"),
        QStringLiteral("/var"),
        QStringLiteral("/srv"),
        QStringLiteral("/opt"),
        QStringLiteral("[swap]"),
        QStringLiteral("(sin montar)")
    });

    const bool isUefi = m_context ? m_context->isUefi : false;
    bool hasEfi = false;
    bool hasRoot = false;
    for (const WorkingPartitionItem& it : m_workingItems) {
        if (!it.isFreeSpace && it.action != QStringLiteral("delete")) {
            if (it.mountPoint == QStringLiteral("/boot/efi")) {
                hasEfi = true;
            }
            if (it.mountPoint == QStringLiteral("/")) {
                hasRoot = true;
            }
        }
    }

    if (isUefi && !hasEfi && maxMiB >= 512) {
        sizeSpin->setValue(512);
        const int vfatIdx = fsCombo->findData(QStringLiteral("vfat"));
        if (vfatIdx >= 0) {
            fsCombo->setCurrentIndex(vfatIdx);
        }
        mountCombo->setCurrentText(QStringLiteral("/boot/efi"));
    } else if (!hasRoot) {
        mountCombo->setCurrentText(QStringLiteral("/"));
    } else {
        mountCombo->setCurrentText(QStringLiteral("/home"));
    }

    connect(fsCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), &dlg, [&](int) {
        const QString selFs = fsCombo->currentData().toString();
        if (selFs == QStringLiteral("swap")) {
            mountCombo->setCurrentText(QStringLiteral("[swap]"));
        } else if (selFs == QStringLiteral("bios_grub")) {
            sizeSpin->setValue(2);
            mountCombo->setCurrentText(QStringLiteral("(sin montar)"));
        } else if (selFs == QStringLiteral("vfat") && isUefi && !hasEfi) {
            mountCombo->setCurrentText(QStringLiteral("/boot/efi"));
        }
    });

    form->addRow(QStringLiteral("Espacio disponible:"), new QLabel(formatSize(freeItem.sizeBytes), &dlg));
    form->addRow(QStringLiteral("Tamaño de partición:"), sizeSpin);
    form->addRow(QString(), sizeSlider);
    form->addRow(QStringLiteral("Sistema de archivos:"), fsCombo);
    form->addRow(QStringLiteral("Punto de montaje:"), mountCombo);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    form->addRow(buttons);

    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    const qint64 chosenBytes = static_cast<qint64>(sizeSpin->value()) * kMiB;
    const qint64 leftoverBytes = freeItem.sizeBytes - chosenBytes;

    WorkingPartitionItem newPart;
    newPart.isFreeSpace = false;
    newPart.sizeBytes = chosenBytes;
    newPart.fsType = fsCombo->currentData().toString();
    QString mp = mountCombo->currentText().trimmed();
    if (mp == QStringLiteral("(sin montar)") || newPart.fsType == QStringLiteral("bios_grub")) {
        mp.clear();
    }
    if (newPart.fsType == QStringLiteral("swap")) {
        mp = QStringLiteral("[swap]");
    }
    newPart.mountPoint = mp;
    newPart.action = QStringLiteral("create");
    newPart.format = (newPart.fsType != QStringLiteral("bios_grub"));
    newPart.isPreexisting = false;

    m_workingItems[row] = newPart;
    if (leftoverBytes >= kMinPartitionBytes) {
        WorkingPartitionItem remFree;
        remFree.isFreeSpace = true;
        remFree.sizeBytes = leftoverBytes;
        remFree.action = QStringLiteral("free");
        m_workingItems.insert(row + 1, remFree);
    } else if (leftoverBytes > 0) {
        m_workingItems[row].sizeBytes += leftoverBytes;
    }

    normalizeWorkingPartitionNumbers(m_disks[diskIdx].path);
    refreshAdvancedTable();
}

void DiskModule::onEditPartitionClicked() {
    const int row = m_advTable->currentRow();
    if (row < 0 || row >= m_workingItems.size()) {
        return;
    }

    WorkingPartitionItem& item = m_workingItems[row];
    if (item.isFreeSpace || item.action == QStringLiteral("delete")) {
        return;
    }

    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Editar Partición %1").arg(item.devicePath));
    dlg.setMinimumWidth(420);

    auto* form = new QFormLayout(&dlg);
    form->setSpacing(12);

    auto* fsCombo = new QComboBox(&dlg);
    for (const QString& fs : m_kernelFilesystems) {
        fsCombo->addItem(fsDescriptionLabel(fs), fs);
    }
    fsCombo->addItem(fsDescriptionLabel(QStringLiteral("swap")), QStringLiteral("swap"));
    fsCombo->addItem(fsDescriptionLabel(QStringLiteral("bios_grub")), QStringLiteral("bios_grub"));
    const int curFsIdx = fsCombo->findData(item.fsType);
    if (curFsIdx >= 0) {
        fsCombo->setCurrentIndex(curFsIdx);
    }

    auto* mountCombo = new QComboBox(&dlg);
    mountCombo->setEditable(true);
    mountCombo->addItems({
        QStringLiteral("/"),
        QStringLiteral("/boot/efi"),
        QStringLiteral("/boot"),
        QStringLiteral("/home"),
        QStringLiteral("/var"),
        QStringLiteral("/srv"),
        QStringLiteral("/opt"),
        QStringLiteral("[swap]"),
        QStringLiteral("(sin montar)")
    });
    mountCombo->setCurrentText(item.mountPoint.isEmpty() ? QStringLiteral("(sin montar)") : item.mountPoint);

    auto* formatCheck = new QCheckBox(QStringLiteral("Formatear esta partición antes de instalar"), &dlg);
    formatCheck->setChecked(item.format || !item.isPreexisting);
    if (!item.isPreexisting) {
        formatCheck->setEnabled(false);
    }

    form->addRow(QStringLiteral("Dispositivo:"), new QLabel(item.devicePath, &dlg));
    form->addRow(QStringLiteral("Tamaño:"), new QLabel(formatSize(item.sizeBytes), &dlg));
    form->addRow(QStringLiteral("Sistema de archivos:"), fsCombo);
    form->addRow(QStringLiteral("Punto de montaje:"), mountCombo);
    form->addRow(QString(), formatCheck);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    form->addRow(buttons);

    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    item.fsType = fsCombo->currentData().toString();
    QString mp = mountCombo->currentText().trimmed();
    if (mp == QStringLiteral("(sin montar)") || item.fsType == QStringLiteral("bios_grub")) {
        mp.clear();
    }
    if (item.fsType == QStringLiteral("swap")) {
        mp = QStringLiteral("[swap]");
    }
    item.mountPoint = mp;
    item.format = (item.fsType == QStringLiteral("bios_grub")) ? false : formatCheck->isChecked();

    if (item.isPreexisting) {
        if (item.action != QStringLiteral("resize")) {
            item.action = item.format ? QStringLiteral("format") : QStringLiteral("keep");
        }
    }

    refreshAdvancedTable();
}

void DiskModule::onResizePartitionClicked() {
    const int diskIdx = m_diskCombo->currentIndex();
    const int row = m_advTable->currentRow();
    if (diskIdx < 0 || diskIdx >= m_disks.size() || row < 0 || row >= m_workingItems.size()) {
        return;
    }

    WorkingPartitionItem& item = m_workingItems[row];
    if (item.isFreeSpace || item.action == QStringLiteral("delete")) {
        return;
    }

    qint64 adjacentFreeBytes = 0;
    const bool hasNextFree = (row + 1 < m_workingItems.size() && m_workingItems[row + 1].isFreeSpace);
    if (hasNextFree) {
        adjacentFreeBytes = m_workingItems[row + 1].sizeBytes;
    }

    const qint64 maxBytes = item.sizeBytes + adjacentFreeBytes;
    const int minMiB = static_cast<int>(kMinPartitionBytes / kMiB);
    const int maxMiB = static_cast<int>(maxBytes / kMiB);
    const int curMiB = static_cast<int>(item.sizeBytes / kMiB);

    if (maxMiB <= minMiB) {
        QMessageBox::information(this, QStringLiteral("Redimensionar"),
                                 QStringLiteral("Esta partición no dispone de margen suficiente para redimensionarse."));
        return;
    }

    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Redimensionar %1").arg(item.devicePath));
    dlg.setMinimumWidth(420);

    auto* form = new QFormLayout(&dlg);
    form->setSpacing(12);

    auto* sizeSpin = new QSpinBox(&dlg);
    sizeSpin->setRange(minMiB, maxMiB);
    sizeSpin->setValue(curMiB);
    sizeSpin->setSuffix(QStringLiteral(" MiB"));

    auto* sizeSlider = new QSlider(Qt::Horizontal, &dlg);
    sizeSlider->setRange(minMiB, maxMiB);
    sizeSlider->setValue(curMiB);

    connect(sizeSpin, QOverload<int>::of(&QSpinBox::valueChanged), sizeSlider, &QSlider::setValue);
    connect(sizeSlider, &QSlider::valueChanged, sizeSpin, &QSpinBox::setValue);

    form->addRow(QStringLiteral("Tamaño actual:"), new QLabel(formatSize(item.sizeBytes), &dlg));
    form->addRow(QStringLiteral("Máximo disponible:"), new QLabel(formatSize(maxBytes), &dlg));
    form->addRow(QStringLiteral("Nuevo tamaño:"), sizeSpin);
    form->addRow(QString(), sizeSlider);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    form->addRow(buttons);

    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    const qint64 newBytes = static_cast<qint64>(sizeSpin->value()) * kMiB;
    const qint64 newFreeBytes = maxBytes - newBytes;

    item.sizeBytes = newBytes;
    if (item.isPreexisting) {
        item.action = QStringLiteral("resize");
    }

    if (hasNextFree) {
        if (newFreeBytes >= kMinPartitionBytes) {
            m_workingItems[row + 1].sizeBytes = newFreeBytes;
        } else {
            item.sizeBytes += newFreeBytes;
            m_workingItems.removeAt(row + 1);
        }
    } else if (newFreeBytes >= kMinPartitionBytes) {
        WorkingPartitionItem freed;
        freed.isFreeSpace = true;
        freed.sizeBytes = newFreeBytes;
        freed.action = QStringLiteral("free");
        m_workingItems.insert(row + 1, freed);
    }

    normalizeWorkingPartitionNumbers(m_disks[diskIdx].path);
    refreshAdvancedTable();
}

void DiskModule::onDeletePartitionClicked() {
    const int diskIdx = m_diskCombo->currentIndex();
    const int row = m_advTable->currentRow();
    if (diskIdx < 0 || diskIdx >= m_disks.size() || row < 0 || row >= m_workingItems.size()) {
        return;
    }

    WorkingPartitionItem& item = m_workingItems[row];
    if (item.isFreeSpace || item.action == QStringLiteral("delete")) {
        return;
    }

    const qint64 freedBytes = item.sizeBytes;
    if (item.isPreexisting) {
        item.action = QStringLiteral("delete");
        item.mountPoint.clear();
        item.format = false;

        WorkingPartitionItem freed;
        freed.isFreeSpace = true;
        freed.sizeBytes = freedBytes;
        freed.action = QStringLiteral("free");
        m_workingItems.insert(row + 1, freed);
    } else {
        item.isFreeSpace = true;
        item.fsType.clear();
        item.mountPoint.clear();
        item.action = QStringLiteral("free");
        item.format = false;
    }

    normalizeWorkingPartitionNumbers(m_disks[diskIdx].path);
    refreshAdvancedTable();
}

void DiskModule::onNewPartitionTableClicked() {
    const int diskIdx = m_diskCombo->currentIndex();
    if (diskIdx < 0 || diskIdx >= m_disks.size()) {
        return;
    }

    const BlockDiskInfo& disk = m_disks[diskIdx];
    const bool isUefi = m_context ? m_context->isUefi : false;
    m_workingTableType = isUefi ? QStringLiteral("gpt") : QStringLiteral("msdos");

    m_workingItems.clear();
    WorkingPartitionItem allFree;
    allFree.isFreeSpace = true;
    allFree.sizeBytes = disk.sizeBytes;
    allFree.action = QStringLiteral("free");
    m_workingItems.append(allFree);

    normalizeWorkingPartitionNumbers(disk.path);
    refreshAdvancedTable();
}

void DiskModule::onResetAdvancedPlanClicked() {
    const int diskIdx = m_diskCombo->currentIndex();
    if (diskIdx >= 0 && diskIdx < m_disks.size()) {
        resetWorkingPartitionsFromDisk(m_disks[diskIdx]);
    }
}

bool DiskModule::validateAdvancedPlan(QString* outReason) const {
    const bool isUefi = m_context ? m_context->isUefi : false;
    bool hasRoot = false;
    bool hasEfi = false;
    QSet<QString> usedMounts;

    for (const WorkingPartitionItem& item : m_workingItems) {
        if (item.isFreeSpace || item.action == QStringLiteral("delete")) {
            continue;
        }

        if (!item.mountPoint.isEmpty() && item.mountPoint != QStringLiteral("[swap]")) {
            if (usedMounts.contains(item.mountPoint)) {
                if (outReason) {
                    *outReason = QStringLiteral("Error: El punto de montaje '%1' está asignado a más de una partición.")
                                     .arg(item.mountPoint);
                }
                return false;
            }
            usedMounts.insert(item.mountPoint);
        }

        if (item.mountPoint == QStringLiteral("/")) {
            hasRoot = true;
            if (!isRootCapableFs(item.fsType)) {
                if (outReason) {
                    *outReason = QStringLiteral("El sistema de archivos '%1' no es válido para la partición raíz (/).")
                                     .arg(item.fsType);
                }
                return false;
            }
        }

        if (item.mountPoint == QStringLiteral("/boot/efi")) {
            if (item.fsType != QStringLiteral("vfat")) {
                if (outReason) {
                    *outReason = QStringLiteral("La partición EFI (/boot/efi) debe tener formato vfat (FAT32).");
                }
                return false;
            }
            hasEfi = true;
        }
    }

    if (isUefi && !hasEfi) {
        if (outReason) {
            *outReason = QStringLiteral("Sistema UEFI detectado: debe crear o asignar una partición EFI (/boot/efi) en formato vfat.");
        }
        return false;
    }

    if (!hasRoot) {
        if (outReason) {
            *outReason = QStringLiteral("Debe crear o asignar una partición para el sistema raíz (/).");
        }
        return false;
    }

    return true;
}

bool DiskModule::isComplete() const {
    const int idx = m_diskCombo->currentIndex();
    if (idx < 0 || idx >= m_disks.size()) {
        return false;
    }

    const BlockDiskInfo& disk = m_disks[idx];
    if (isDiskBlocked(disk) || disk.sizeBytes < kMinInstallDiskBytes) {
        return false;
    }

    if (m_autoModeCheck->isChecked()) {
        if (m_autoPlannedParts.isEmpty()) {
            return false;
        }
    } else {
        if (!validateAdvancedPlan(nullptr)) {
            return false;
        }
    }

    return validateBootloader(nullptr, nullptr);
}

bool DiskModule::validate(InstallContext* context, QString* errorMessage) {
    if (!context) {
        return false;
    }

    const int idx = m_diskCombo->currentIndex();
    if (idx < 0 || idx >= m_disks.size()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Seleccione una unidad de almacenamiento válida.");
        }
        return false;
    }

    const BlockDiskInfo& disk = m_disks[idx];
    if (isDiskBlocked(disk)) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("No puede seleccionar el disco donde se ejecuta el sistema anfitrión (%1).").arg(disk.path);
        }
        return false;
    }

    if (disk.sizeBytes < kMinInstallDiskBytes) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("El disco seleccionado (%1) es demasiado pequeño. Se requieren al menos 8 GiB.").arg(formatSize(disk.sizeBytes));
        }
        return false;
    }

    QString bootReason;
    if (!validateBootloader(&bootReason, nullptr)) {
        if (errorMessage) {
            *errorMessage = bootReason;
        }
        return false;
    }

    context->targetDisk = disk.path;
    context->autoPartition = m_autoModeCheck->isChecked();
    context->partitionTableType = context->isUefi ? QStringLiteral("gpt") : QStringLiteral("msdos");
    context->efiPartition.clear();
    context->rootPartition.clear();
    context->swapPartition.clear();
    context->partitionPlan.clear();
    context->bootloader = selectedBootloaderId();

    if (context->autoPartition) {
        context->rootFilesystem = m_autoFsCombo->currentData().toString();
        context->createSwap = m_autoSwapCheck->isChecked();
        context->partitionPlan = m_autoPlannedParts;

        for (const PlannedPartition& p : m_autoPlannedParts) {
            if (p.mountPoint == QStringLiteral("/boot/efi")) {
                context->efiPartition = p.devicePath;
            } else if (p.mountPoint == QStringLiteral("/")) {
                context->rootPartition = p.devicePath;
            } else if (p.fsType == QStringLiteral("swap")) {
                context->swapPartition = p.devicePath;
            }
        }
    } else {
        QString reason;
        if (!validateAdvancedPlan(&reason)) {
            if (errorMessage) {
                *errorMessage = reason;
            }
            return false;
        }

        context->partitionTableType = m_workingTableType;
        context->createSwap = false;

        for (const WorkingPartitionItem& item : m_workingItems) {
            if (item.isFreeSpace) {
                continue;
            }

            PlannedPartition op;
            op.devicePath = item.devicePath;
            op.action = item.action;
            op.fsType = item.fsType;
            op.mountPoint = item.mountPoint;
            op.sizeBytes = item.sizeBytes;
            op.format = item.format;
            context->partitionPlan.append(op);

            if (item.action == QStringLiteral("delete")) {
                continue;
            }
            if (item.mountPoint == QStringLiteral("/boot/efi")) {
                context->efiPartition = item.devicePath;
            } else if (item.mountPoint == QStringLiteral("/")) {
                context->rootPartition = item.devicePath;
                context->rootFilesystem = item.fsType;
            } else if (item.fsType == QStringLiteral("swap") || item.mountPoint == QStringLiteral("[swap]")) {
                context->swapPartition = item.devicePath;
                context->createSwap = true;
            }
        }
    }

    context->bootloaderTarget = context->isUefi ? context->efiPartition : context->targetDisk;
    return true;
}

QString DiskModule::formatSize(qint64 bytes) {
    if (bytes >= kGiB) {
        return QStringLiteral("%1 GiB").arg(static_cast<double>(bytes) / kGiB, 0, 'f', 1);
    }
    if (bytes >= kMiB) {
        return QStringLiteral("%1 MiB").arg(bytes / kMiB);
    }
    return QStringLiteral("%1 B").arg(bytes);
}

QString DiskModule::makePartitionPath(const QString& diskPath, int partNumber) {
    if (!diskPath.isEmpty() && diskPath.at(diskPath.size() - 1).isDigit()) {
        return QStringLiteral("%1p%2").arg(diskPath).arg(partNumber);
    }
    return QStringLiteral("%1%2").arg(diskPath).arg(partNumber);
}

qint64 DiskModule::detectRecommendedSwapBytes(qint64 diskSizeBytes) {
    qint64 ramBytes = 4LL * kGiB;
    QFile memInfo(QStringLiteral("/proc/meminfo"));
    if (memInfo.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const QString content = QString::fromUtf8(memInfo.readAll());
        for (const QString& line : content.split(QLatin1Char('\n'))) {
            if (line.startsWith(QStringLiteral("MemTotal:"))) {
                const QStringList parts = line.simplified().split(QLatin1Char(' '));
                if (parts.size() >= 2) {
                    ramBytes = parts[1].toLongLong() * 1024LL;
                }
                break;
            }
        }
    }

    qint64 swap = (ramBytes <= 4LL * kGiB) ? (4LL * kGiB) : (2LL * kGiB);
    if (diskSizeBytes < 20LL * kGiB && swap > 1LL * kGiB) {
        swap = 1LL * kGiB;
    }
    return swap;
}
