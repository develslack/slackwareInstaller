#include "PackageEngine.h"

#include <QSet>
#include <algorithm>

QStringList PackageEngine::workstationCuratedXap() {
    // Paquetes esenciales de escritorio en xap/: ofimática (Calligra), navegador, multimedia y utilidades
    return {
        QStringLiteral("calligra"),
        QStringLiteral("mozilla-firefox"),
        QStringLiteral("mozilla-thunderbird"),
        QStringLiteral("audacious"),
        QStringLiteral("audacious-plugins"),
        QStringLiteral("mplayer"),
        QStringLiteral("xine-lib"),
        QStringLiteral("xine-ui"),
        QStringLiteral("gimp"),
        QStringLiteral("xpdf"),
        QStringLiteral("gvfs"),
        QStringLiteral("blueman"),
        QStringLiteral("network-manager-applet"),
        QStringLiteral("xterm"),
        QStringLiteral("rxvt-unicode"),
        QStringLiteral("x11-skel"),
        QStringLiteral("gkrellm"),
        QStringLiteral("pidgin"),
        QStringLiteral("transmission")
    };
}

QStringList PackageEngine::serverMinimalXap() {
    // Entorno gráfico mínimo y ligero para administración local de servidor
    return {
        QStringLiteral("blackbox"),
        QStringLiteral("xterm"),
        QStringLiteral("x11-skel"),
        QStringLiteral("network-manager-applet")
    };
}

PackageResolutionResult PackageEngine::resolve(
    const QVector<SlackPackageInfo>& catalog,
    SystemProfile profile,
    const QStringList& desktopEnvironments,
    const QStringList& extraSeries) {

    PackageResolutionResult result;

    // 1. Instalación Full: incluye absolutamente todos los paquetes del catálogo
    if (profile == SystemProfile::Full) {
        QSet<QString> allSeries;
        for (const SlackPackageInfo& pkg : catalog) {
            result.packages.append(pkg);
            result.compressedKb += pkg.compressedSizeKb;
            result.uncompressedKb += pkg.uncompressedSizeKb;
            if (!pkg.series.isEmpty()) {
                allSeries.insert(pkg.series);
            }
        }
        result.activeSeries = allSeries.values();
        result.activeSeries.sort();
        return result;
    }

    // 2. Series base obligatorias para estabilidad sin dependencias rotas
    // a (base), ap (utilidades), l (librerías compartidas), n (red y servidores), x (Xorg), f (fuentes)
    QSet<QString> fullSeries = {
        QStringLiteral("a"),
        QStringLiteral("ap"),
        QStringLiteral("l"),
        QStringLiteral("n"),
        QStringLiteral("x"),
        QStringLiteral("f")
    };

    if (desktopEnvironments.contains(QStringLiteral("kde"))) {
        fullSeries.insert(QStringLiteral("kde"));
    }
    if (desktopEnvironments.contains(QStringLiteral("xfce"))) {
        fullSeries.insert(QStringLiteral("xfce"));
    }

    // Power Station suma todo el stack de desarrollo (d + tcl) y toda la serie xap
    if (profile == SystemProfile::PowerStation) {
        fullSeries.insert(QStringLiteral("d"));
        fullSeries.insert(QStringLiteral("tcl"));
        fullSeries.insert(QStringLiteral("xap"));
    }

    for (const QString& extra : extraSeries) {
        if (!extra.trimmed().isEmpty()) {
            fullSeries.insert(extra.trimmed());
        }
    }

    // Paquetes específicos de xap/ cuando no se instala la serie xap completa
    QSet<QString> allowedXapPackages;
    if (!fullSeries.contains(QStringLiteral("xap"))) {
        if (profile == SystemProfile::Workstation) {
            for (const QString& name : workstationCuratedXap()) {
                allowedXapPackages.insert(name);
            }
        } else if (profile == SystemProfile::Server) {
            for (const QString& name : serverMinimalXap()) {
                allowedXapPackages.insert(name);
            }
        }

        // Gestores de ventana livianos seleccionables desde xap/
        if (desktopEnvironments.contains(QStringLiteral("blackbox"))) {
            allowedXapPackages.insert(QStringLiteral("blackbox"));
        }
        if (desktopEnvironments.contains(QStringLiteral("fluxbox"))) {
            allowedXapPackages.insert(QStringLiteral("fluxbox"));
        }
        if (desktopEnvironments.contains(QStringLiteral("windowmaker"))) {
            allowedXapPackages.insert(QStringLiteral("windowmaker"));
        }
    }

    QSet<QString> effectiveSeries = fullSeries;
    if (!allowedXapPackages.isEmpty()) {
        effectiveSeries.insert(QStringLiteral("xap"));
    }

    for (const SlackPackageInfo& pkg : catalog) {
        bool includePkg = false;
        if (fullSeries.contains(pkg.series)) {
            includePkg = true;
        } else if (pkg.series == QStringLiteral("xap") && allowedXapPackages.contains(pkg.baseName)) {
            includePkg = true;
        }

        if (includePkg) {
            result.packages.append(pkg);
            result.compressedKb += pkg.compressedSizeKb;
            result.uncompressedKb += pkg.uncompressedSizeKb;
        }
    }

    result.activeSeries = effectiveSeries.values();
    result.activeSeries.sort();
    return result;
}

QString PackageEngine::formatKbSize(qint64 sizeKb) {
    const double mib = static_cast<double>(sizeKb) / 1024.0;
    if (mib >= 1024.0) {
        return QStringLiteral("%1 GiB").arg(mib / 1024.0, 0, 'f', 2);
    }
    return QStringLiteral("%1 MiB").arg(mib, 0, 'f', 1);
}
