#pragma once

#include <QIcon>
#include <QPixmap>
#include "core/InstallContext.h"

class ProfileIcons {
public:
    // Genera el pixmap vectorial (o carga :/icons/profile_*.png si existe)
    static QPixmap pixmapForProfile(SystemProfile profile, int size = 48, bool selected = false);
    static QIcon iconForProfile(SystemProfile profile, int size = 48);
};
