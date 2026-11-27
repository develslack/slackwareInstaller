#include <QApplication>
#include <QFile>
#include <QFont>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QScreen>
#include <QTimer>
#include <QtPlugin>
#include <cstdio>

#include "core/DisplayManager.h"
#include "ui/MainWindow.h"
#include "ui/SplashProbeWidget.h"

#ifdef SLACK_STATIC_BUILD
Q_IMPORT_PLUGIN(QLinuxFbIntegrationPlugin)
Q_IMPORT_PLUGIN(QEvdevKeyboardPlugin)
Q_IMPORT_PLUGIN(QEvdevMousePlugin)
#endif

static bool isFramebufferSession(int argc, char* argv[]) {
    const QByteArray envPlatform = qgetenv("QT_QPA_PLATFORM");
    if (envPlatform.contains("linuxfb") || envPlatform.contains("eglfs")) {
        return true;
    }
    for (int i = 1; i < argc; ++i) {
        const QByteArray arg(argv[i]);
        if (arg.contains("linuxfb") || arg.contains("eglfs")) {
            return true;
        }
    }
#ifdef SLACK_STATIC_BUILD
    return qEnvironmentVariableIsEmpty("DISPLAY") &&
           qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY") &&
           QFile::exists(QStringLiteral("/dev/fb0"));
#else
    return false;
#endif
}

static void loadEmbeddedFonts() {
    const QStringList fontPaths = {
        QStringLiteral(":/fonts/Inter-Regular.ttf"),
        QStringLiteral(":/fonts/DejaVuSans.ttf")
    };

    for (const QString& path : fontPaths) {
        if (QFile::exists(path)) {
            const int fontId = QFontDatabase::addApplicationFont(path);
            if (fontId != -1) {
                const QStringList families = QFontDatabase::applicationFontFamilies(fontId);
                if (!families.isEmpty()) {
                    QApplication::setFont(QFont(families.first(), 10));
                    break;
                }
            }
        }
    }
}

int main(int argc, char* argv[]) {
    const bool fbSession = isFramebufferSession(argc, argv);

    if (fbSession && qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM")) {
        qputenv("QT_QPA_PLATFORM", "linuxfb:fb=/dev/fb0");
    } else if (!fbSession &&
               qEnvironmentVariableIsEmpty("DISPLAY") &&
               qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY") &&
               qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM")) {
        std::fprintf(stderr,
                     "[slackInstaller] Error: No hay servidor grafico activo.\n");
        return 1;
    }

    DisplayManager::prepareEnvironment(fbSession);

#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#endif

    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("slackInstaller"));
    app.setApplicationDisplayName(QStringLiteral("Slackware NetInstaller"));
    app.setApplicationVersion(QStringLiteral(APP_VERSION));
    app.setOrganizationName(QStringLiteral("SlackwareCommunity"));
    app.setQuitOnLastWindowClosed(false);

    loadEmbeddedFonts();

    const QString platform = QGuiApplication::platformName();
    const bool isNoWmPlatform = fbSession ||
                                platform == QStringLiteral("linuxfb") ||
                                platform == QStringLiteral("eglfs");
    const bool forceFullScreen = !app.arguments().contains(QStringLiteral("--windowed"));

    auto* splash = new SplashProbeWidget(forceFullScreen);
    auto* window = new MainWindow();

    QScreen* primary = QGuiApplication::primaryScreen();
    if (forceFullScreen) {
        if (primary) {
            splash->setGeometry(primary->geometry());
        }
        if (isNoWmPlatform) {
            splash->setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
        }
        splash->showFullScreen();
    } else {
        splash->resize(920, 600);
        if (primary) {
            const QRect avail = primary->availableGeometry();
            splash->move(avail.center() - splash->rect().center());
        }
        splash->show();
    }

    splash->raise();
    splash->activateWindow();

    QObject::connect(splash, &SplashProbeWidget::probeCompleted, window,
                     [&app, window, splash, isNoWmPlatform, forceFullScreen](const InstallContext& detectedCtx) {
                         window->setInitialContext(detectedCtx);

                         auto bindScreen = [window, forceFullScreen](QScreen* screen) {
                             if (!screen) {
                                 return;
                             }
                             window->adaptToScreen(screen, forceFullScreen);
                             if (!forceFullScreen) {
                                 const QRect avail = screen->availableGeometry();
                                 window->move(avail.center() - window->rect().center());
                             }
                             QObject::connect(screen, &QScreen::geometryChanged, window,
                                              [window, screen, forceFullScreen](const QRect&) {
                                                  window->adaptToScreen(screen, forceFullScreen);
                                              });
                         };

                         if (QScreen* scr = QGuiApplication::primaryScreen()) {
                             bindScreen(scr);
                         }
                         QObject::connect(&app, &QGuiApplication::screenAdded, window, bindScreen);

                         if (forceFullScreen) {
                             if (isNoWmPlatform) {
                                 window->setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
                             }
                             window->showFullScreen();
                         } else {
                             window->show();
                         }

                         window->raise();
                         window->activateWindow();

                         splash->hide();
                         splash->deleteLater();

                         QTimer::singleShot(300, &app, [&app]() {
                             app.setQuitOnLastWindowClosed(true);
                         });
                     });

    splash->startProbing();

    return app.exec();
}
