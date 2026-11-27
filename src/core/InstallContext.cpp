#include "InstallContext.h"

void InstallContext::reset() {
    *this = InstallContext{};
}

QString InstallContext::profileDisplayName() const {
    switch (profile) {
    case SystemProfile::Workstation:
        return QStringLiteral("Workstation (Escritorio clásico)");
    case SystemProfile::Server:
        return QStringLiteral("Server (Consola, red y servicios)");
    case SystemProfile::PowerStation:
        return QStringLiteral("Power Station (Workstation + Desarrollo completo)");
    }
    return QStringLiteral("Personalizado");
}

QStringList InstallContext::defaultSeriesForProfile() const {
    // Series base de Slackware: a (base), ap (apps CLI), l (librerías), n (red)
    QStringList series = {
        QStringLiteral("a"),
        QStringLiteral("ap"),
        QStringLiteral("l"),
        QStringLiteral("n")
    };

    if (profile == SystemProfile::Server) {
        return series;
    }

    // Workstation y PowerStation añaden entorno gráfico y fuentes
    series << QStringLiteral("x")
           << QStringLiteral("xap")
           << QStringLiteral("f");

    if (desktopEnvironment == QStringLiteral("kde")) {
        series << QStringLiteral("kde");
    } else if (desktopEnvironment == QStringLiteral("xfce")) {
        series << QStringLiteral("xfce");
    }

    if (profile == SystemProfile::PowerStation) {
        // Serie d: GCC, Clang, CMake, Git, Python, cabeceras de desarrollo
        series << QStringLiteral("d");
    }

    return series;
}
