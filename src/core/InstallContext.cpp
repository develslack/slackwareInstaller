#include "InstallContext.h"

void InstallContext::reset() {
    *this = InstallContext{};
}

QString InstallContext::profileDisplayName() const {
    switch (profile) {
    case SystemProfile::Workstation:
        return QStringLiteral("1. Workstation (Ofimática, Multimedia, Navegación y KDE)");
    case SystemProfile::Server:
        return QStringLiteral("2. Server (Apache, MariaDB, PHP, Samba, SSH + Blackbox)");
    case SystemProfile::PowerStation:
        return QStringLiteral("3. Power Station (Desarrollo completo + Servidores + Multi-Escritorio)");
    case SystemProfile::Full:
        return QStringLiteral("4. Instalación Full (Todos los paquetes de Slackware)");
    }
    return QStringLiteral("Personalizado");
}

QStringList InstallContext::defaultSeriesForProfile() const {
    if (profile == SystemProfile::Full) {
        return {
            QStringLiteral("a"), QStringLiteral("ap"), QStringLiteral("d"),
            QStringLiteral("e"), QStringLiteral("f"), QStringLiteral("k"),
            QStringLiteral("kde"), QStringLiteral("l"), QStringLiteral("n"),
            QStringLiteral("t"), QStringLiteral("tcl"), QStringLiteral("x"),
            QStringLiteral("xap"), QStringLiteral("xfce"), QStringLiteral("y")
        };
    }

    QStringList series = {
        QStringLiteral("a"),
        QStringLiteral("ap"),
        QStringLiteral("l"),
        QStringLiteral("n"),
        QStringLiteral("x"),
        QStringLiteral("f"),
        QStringLiteral("xap")
    };

    if (desktopEnvironments.contains(QStringLiteral("kde"))) {
        series << QStringLiteral("kde");
    }
    if (desktopEnvironments.contains(QStringLiteral("xfce"))) {
        series << QStringLiteral("xfce");
    }

    if (profile == SystemProfile::PowerStation) {
        series << QStringLiteral("d") << QStringLiteral("tcl");
    }

    return series;
}
