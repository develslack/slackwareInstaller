#pragma once

#include <QString>
#include <QStringList>
#include <QVector>
#include <QtGlobal>
#include "PackageTypes.h"

enum class SystemProfile {
    Workstation,
    Server,
    PowerStation,
    Full
};

struct PlannedPartition {
    QString devicePath;     // Ej: "/dev/sdb1"
    QString action;         // "create", "format", "resize", "keep", "delete"
    QString fsType;         // Ej: "ext4", "btrfs", "xfs", "reiserfs", "vfat", "swap"
    QString mountPoint;     // Ej: "/", "/boot/efi", "/home", "[swap]", ""
    qint64 sizeBytes = 0;
    bool format = true;
};

struct InstallContext {
    // 1. Hardware y entorno detectado en el arranque
    bool isUefi = false;
    bool isRoot = false;
    QString displayBackend;
    QString displayConnector;
    QString screenResolution;
    QString minResolution;
    QString maxResolution;
    double displayScaleFactor = 1.0;
    int inputDevicesCount = 0;
    QStringList detectedDisks;
    QStringList detectedInterfaces;

    // 2. Regionalización
    QString language = QStringLiteral("es_ES");
    QString keymap = QStringLiteral("es");

    // 3. Red y repositorio
    QString networkInterface;
    bool useDhcp = true;
    QString staticIp;
    QString netmask;
    QString gateway;
    QString dns;
    QString slackwareVersion = QStringLiteral("slackware64-15.0");
    QString mirrorUrl = QStringLiteral("https://mirrors.slackware.com/slackware/slackware64-15.0/");
    QVector<SlackPackageInfo> packageCatalog;

    // 4. Almacenamiento y Gestor de Arranque
    QString targetDisk;
    QString partitionTableType = QStringLiteral("gpt"); // "gpt" (UEFI) o "msdos" (MBR/Legacy)
    bool autoPartition = true;
    QString rootFilesystem = QStringLiteral("ext4");
    bool createSwap = true;
    QString efiPartition;
    QString rootPartition;
    QString swapPartition;
    QString bootloader = QStringLiteral("grub"); // "grub", "elilo", "lilo"
    QString bootloaderTarget;                     // Ej: "/dev/sdb1" (UEFI) o "/dev/sdb" (MBR)
    QVector<PlannedPartition> partitionPlan;

    // 5. Perfil y paquetes
    SystemProfile profile = SystemProfile::Workstation;
    QStringList desktopEnvironments = {QStringLiteral("kde")}; // "kde", "xfce", "blackbox", "fluxbox", "windowmaker"
    QStringList selectedSeries;
    QVector<SlackPackageInfo> resolvedPackages;
    qint64 totalDownloadKb = 0;
    qint64 totalInstalledKb = 0;

    // 6. Usuarios, shell, sesión gráfica y configuración final
    QString hostname = QStringLiteral("slackbox");
    QString timezone = QStringLiteral("America/Argentina/Buenos_Aires");
    QString rootPassword;
    QString username;
    QString userFullName;
    QString userPassword;
    QString userShell = QStringLiteral("/bin/bash");
    QString defaultDesktop = QStringLiteral("kde");
    bool graphicalLogin = true; // true = runlevel 4 (SDDM/X11), false = runlevel 3 (consola + startx)
    bool enableSudo = true;
    QStringList userGroups = {
        QStringLiteral("wheel"),
        QStringLiteral("audio"),
        QStringLiteral("video"),
        QStringLiteral("netdev"),
        QStringLiteral("plugdev"),
        QStringLiteral("power"),
        QStringLiteral("cdrom"),
        QStringLiteral("scanner"),
        QStringLiteral("lp")
    };

    // 7. Persistencia y confirmación
    QString configFilePath;
    bool installationConfirmed = false;

    void reset();
    QString profileDisplayName() const;
    QStringList defaultSeriesForProfile() const;
};
