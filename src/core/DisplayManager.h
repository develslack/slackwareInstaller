#pragma once

#include <QList>
#include <QSize>
#include <QString>

class QScreen;

enum class ScreenTier {
    Compact,   // <= 1024x768 (monitores pequeños, KVM, netbooks)
    Standard,  // 1280x720 .. 1920x1200 (HD / Full HD)
    HiDPI      // >= 2560x1440 (2K / 4K)
};

struct DisplayInfo {
    QSize currentResolution;
    QSize minResolution;
    QSize maxResolution;
    QList<QSize> supportedModes;
    double scaleFactor = 1.0;
    ScreenTier tier = ScreenTier::Standard;
    QString connectorName;

    QString summaryText() const;
};

class DisplayManager {
public:
    // Debe llamarse ANTES de instanciar QApplication para fijar QT_SCALE_FACTOR en linuxfb
    static DisplayInfo prepareEnvironment(bool isFramebuffer);

    // Consulta conectores DRM/fb0 del kernel y la geometría activa de QScreen
    static DisplayInfo detectDisplay(QScreen* screen = nullptr);

private:
    static QList<QSize> readKernelModes(QString* outConnector = nullptr);
    static QSize readCurrentFramebufferSize();
    static double computeScaleFactor(const QSize& resolution, QScreen* screen);
    static ScreenTier classifyTier(const QSize& effectiveResolution);
};
