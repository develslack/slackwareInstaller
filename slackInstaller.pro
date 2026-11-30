TEMPLATE = app
TARGET = slackInstaller

QT += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17
CONFIG -= app_bundle

# Mantener compatibilidad limpia hacia Qt6 marcando APIs obsoletas de Qt 5.15
DEFINES += QT_DEPRECATED_WARNINGS \
           APP_VERSION=\\\"0.1.0\\\"

# Salida limpia en build/slackInstaller y carpetas ocultas para artefactos intermedios
isEmpty(DESTDIR) {
    DESTDIR = $$PWD/build
}
OBJECTS_DIR = $$DESTDIR/.obj
MOC_DIR     = $$DESTDIR/.moc
RCC_DIR     = $$DESTDIR/.rcc
UI_DIR      = $$DESTDIR/.ui

# Rutas de cabecera para incluir módulos sin rutas relativas complejas
INCLUDEPATH += $$PWD/src \
               $$PWD/src/core \
               $$PWD/src/modules \
               $$PWD/src/ui

# Configuración específica cuando se compila contra Qt estático para el initramfs
static_build {
    DEFINES += SLACK_STATIC_BUILD
    QTPLUGIN += qlinuxfb qevdevkeyboard qevdevmouse qevdevtouch
    QMAKE_LFLAGS += -static-libgcc -static-libstdc++
}

# Fuentes principales
SOURCES += \
    src/main.cpp \
    src/ui/MainWindow.cpp \
    src/ui/SplashProbeWidget.cpp \
    src/ui/ProfileIcons.cpp \
    #src/ui/StepSidebar.cpp \
    src/core/InstallContext.cpp \
    src/core/DisplayManager.cpp \
    src/core/MirrorClient.cpp \
    src/core/PackageEngine.cpp \
    src/core/ConfigStorage.cpp \
    #src/core/HardwareProbe.cpp \
    #src/core/ProcessRunner.cpp \
    #src/core/MirrorClient.cpp \
    #src/core/PackageEngine.cpp \
    src/modules/WelcomeModule.cpp \
    src/modules/NetworkModule.cpp \
    src/modules/UserModule.cpp \
    src/modules/DiskModule.cpp \
    src/modules/ProfileModule.cpp \
    src/modules/SummaryModule.cpp
    #src/modules/NetworkModule.cpp \
    #src/modules/DiskModule.cpp \
    #src/modules/ProfileModule.cpp \
    #src/modules/UserModule.cpp \
    #src/modules/InstallModule.cpp

# Cabeceras
HEADERS += \
    src/ui/MainWindow.h \
    src/ui/SplashProbeWidget.h \
    src/ui/ProfileIcons.h \
    src/core/PackageTypes.h \
    src/core/MirrorClient.h \
    #src/ui/StepSidebar.h \
    src/core/InstallContext.h \
    src/core/DisplayManager.h \
    src/core/PackageEngine.h \
    src/core/ConfigStorage.h \
    #src/core/HardwareProbe.h \
    #src/core/ProcessRunner.h \
    #src/core/MirrorClient.h \
    #src/core/PackageEngine.h \
    src/modules/IInstallerModule.h \
    src/modules/WelcomeModule.h \
    src/modules/NetworkModule.h \
    src/modules/UserModule.h \
    src/modules/DiskModule.h \
    src/modules/ProfileModule.h \
    src/modules/SummaryModule.h
    #src/modules/NetworkModule.h \
    #src/modules/DiskModule.h \
    #src/modules/ProfileModule.h \
    #src/modules/UserModule.h \
    #src/modules/InstallModule.h

# Recursos embebidos (fuentes TTF, iconos, QSS)
#RESOURCES += \
#    resources/resources.qrc
