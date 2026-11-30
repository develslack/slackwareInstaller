#include "ConfigStorage.h"
#include "InstallContext.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QSaveFile>
#include <QStorageInfo>
#include <QTextStream>
#include <unistd.h>

namespace {

bool isDirectoryWritable(const QString& dirPath) {
    QDir dir(dirPath);
    if (!dir.exists()) {
        return false;
    }
    const QString probePath = dir.filePath(QStringLiteral(".slack_probe_%1").arg(::getpid()));
    QFile probe(probePath);
    if (!probe.open(QIODevice::WriteOnly)) {
        return false;
    }
    probe.close();
    probe.remove();
    return true;
}

} // namespace

QString ConfigStorage::resolveConfigFilePath() {
    const QString fileName = QStringLiteral("slackware-install.conf");

    if (::geteuid() != 0) {
        return QDir::current().filePath(fileName);
    }

    const QStringList usbCandidates = {
        QStringLiteral("/mnt/usb"),
        QStringLiteral("/usb"),
        QStringLiteral("/boot"),
        QStringLiteral("/media/usb")
    };

    for (const QString& candidate : usbCandidates) {
        if (isDirectoryWritable(candidate)) {
            return QDir(candidate).filePath(fileName);
        }
    }

    for (const QStorageInfo& volume : QStorageInfo::mountedVolumes()) {
        if (!volume.isValid() || !volume.isReady() || volume.isReadOnly()) {
            continue;
        }
        const QString root = volume.rootPath();
        if (root.startsWith(QStringLiteral("/media/")) ||
            root.startsWith(QStringLiteral("/run/media/")) ||
            root.startsWith(QStringLiteral("/mnt/usb"))) {
            if (isDirectoryWritable(root)) {
                return QDir(root).filePath(fileName);
            }
        }
    }

    const QString runtimeDir = QStringLiteral("/run/slack-installer");
    QDir().mkpath(runtimeDir);
    return QDir(runtimeDir).filePath(fileName);
}

QString ConfigStorage::serializeToConf(const InstallContext& context, int completedStep) {
    QString output;
    QTextStream out(&output);

    out << "# ============================================================================\n";
    out << "# Slackware NetInstaller - Archivo de configuración generado dinámicamente\n";
    out << "# Actualizado: " << QDateTime::currentDateTime().toString(Qt::ISODate) << "\n";
    out << "# Última etapa validada: " << completedStep << "\n";
    out << "# ============================================================================\n\n";

    out << "[Hardware]\n";
    out << "FIRMWARE_MODE=" << (context.isUefi ? "UEFI" : "LEGACY_BIOS_MBR") << "\n";
    out << "DISPLAY_BACKEND=" << context.displayBackend << "\n";
    out << "SCREEN_RESOLUTION=" << context.screenResolution << "\n";
    out << "RESOLUTION_RANGE=" << context.minResolution << ".." << context.maxResolution << "\n";
    out << "DETECTED_DISKS=" << context.detectedDisks.join(QLatin1Char(',')) << "\n\n";

    out << "[Locale]\n";
    out << "LANGUAGE=" << context.language << "\n";
    out << "KEYMAP=" << context.keymap << "\n\n";

    out << "[Network]\n";
    out << "INTERFACE=" << context.networkInterface << "\n";
    out << "IP_MODE=" << (context.useDhcp ? "DHCP" : "STATIC") << "\n";
    if (!context.useDhcp) {
        out << "STATIC_IP=" << context.staticIp << "\n";
        out << "NETMASK=" << context.netmask << "\n";
        out << "GATEWAY=" << context.gateway << "\n";
        out << "DNS=" << context.dns << "\n";
    }
    out << "SLACKWARE_BRANCH=" << context.slackwareVersion << "\n";
    out << "MIRROR_URL=" << context.mirrorUrl << "\n";
    out << "INDEXED_PACKAGES=" << context.packageCatalog.size() << "\n\n";

    out << "[Storage]\n";
    out << "TARGET_DISK=" << context.targetDisk << "\n";
    out << "PARTITION_TABLE=" << context.partitionTableType << "\n";
    out << "PARTITION_MODE=" << (context.autoPartition ? "AUTO" : "ADVANCED") << "\n";
    out << "ROOT_FILESYSTEM=" << context.rootFilesystem << "\n";
    out << "CREATE_SWAP=" << (context.createSwap ? "yes" : "no") << "\n";
    out << "EFI_PARTITION=" << context.efiPartition << "\n";
    out << "ROOT_PARTITION=" << context.rootPartition << "\n";
    out << "SWAP_PARTITION=" << context.swapPartition << "\n";
    out << "BOOTLOADER=" << context.bootloader << "\n";
    out << "BOOTLOADER_TARGET=" << context.bootloaderTarget << "\n";
    out << "PARTITION_OPERATIONS_COUNT=" << context.partitionPlan.size() << "\n";
    for (int i = 0; i < context.partitionPlan.size(); ++i) {
        const PlannedPartition& p = context.partitionPlan[i];
        const qint64 sizeMiB = p.sizeBytes / (1024LL * 1024LL);
        out << "PART_OP_" << (i + 1) << "="
            << p.devicePath << "|"
            << p.action << "|"
            << p.fsType << "|"
            << (p.mountPoint.isEmpty() ? QStringLiteral("none") : p.mountPoint) << "|"
            << sizeMiB << "MiB|"
            << (p.format ? "format" : "keep_data") << "\n";
    }
    out << "\n";

    out << "[Packages]\n";
    out << "SYSTEM_PROFILE=" << context.profileDisplayName() << "\n";
    out << "DESKTOP_ENVIRONMENTS=" << context.desktopEnvironments.join(QLatin1Char(',')) << "\n";
    const QStringList series = context.selectedSeries.isEmpty()
                                   ? context.defaultSeriesForProfile()
                                   : context.selectedSeries;
    out << "PACKAGE_SERIES=" << series.join(QLatin1Char(',')) << "\n";
    out << "RESOLVED_PACKAGES_COUNT=" << context.resolvedPackages.size() << "\n";
    out << "ESTIMATED_DOWNLOAD_MIB=" << (context.totalDownloadKb / 1024LL) << "\n";
    out << "ESTIMATED_INSTALLED_MIB=" << (context.totalInstalledKb / 1024LL) << "\n\n";

    out << "[System]\n";
    out << "HOSTNAME=" << context.hostname << "\n";
    out << "TIMEZONE=" << context.timezone << "\n";
    out << "ROOT_PASSWORD_SET=" << (context.rootPassword.isEmpty() ? "no" : "yes") << "\n";
    out << "PRIMARY_USER=" << context.username << "\n";
    out << "USER_FULL_NAME=\"" << context.userFullName << "\"\n";
    out << "USER_PASSWORD_SET=" << (context.userPassword.isEmpty() ? "no" : "yes") << "\n";
    out << "USER_SHELL=" << context.userShell << "\n";
    out << "DEFAULT_DESKTOP=" << context.defaultDesktop << "\n";
    out << "BOOT_RUNLEVEL=" << (context.graphicalLogin ? "4" : "3") << "\n";
    out << "USER_GROUPS=" << context.userGroups.join(QLatin1Char(',')) << "\n";
    out << "ENABLE_SUDO=" << (context.enableSudo ? "yes" : "no") << "\n";

    return output;
}

bool ConfigStorage::saveContext(InstallContext& context, int completedStep, QString* outError) {
    if (context.configFilePath.isEmpty()) {
        context.configFilePath = resolveConfigFilePath();
    }

    QSaveFile file(context.configFilePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (outError) {
            *outError = QStringLiteral("No se pudo abrir '%1' para escribir la configuración: %2")
                            .arg(context.configFilePath, file.errorString());
        }
        return false;
    }

    const QByteArray data = serializeToConf(context, completedStep).toUtf8();
    if (file.write(data) != data.size()) {
        if (outError) {
            *outError = QStringLiteral("Error de escritura en '%1'.").arg(context.configFilePath);
        }
        file.cancelWriting();
        return false;
    }

    if (!file.commit()) {
        if (outError) {
            *outError = QStringLiteral("No se pudo confirmar el guardado atómico en '%1'.").arg(context.configFilePath);
        }
        return false;
    }

    return true;
}
