#pragma once

#include <QElapsedTimer>
#include <QTimer>
#include <QWidget>
#include "core/InstallContext.h"

class QLabel;
class QProgressBar;

class SplashLogoCanvas : public QWidget {
    Q_OBJECT

public:
    explicit SplashLogoCanvas(QWidget* parent = nullptr);
    void setPhase(qreal angleDegrees, qreal pulseFactor);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    qreal m_angle = 0.0;
    qreal m_pulse = 0.0;
};

class SplashProbeWidget : public QWidget {
    Q_OBJECT

public:
    explicit SplashProbeWidget(bool fullScreenMode, QWidget* parent = nullptr);
    void startProbing();

signals:
    void probeCompleted(const InstallContext& detectedContext);

private slots:
    void onAnimationTick();
    void runNextProbeStage();

private:
    void setupUi();
    void probeDisplayStage();
    void probeInputStage();
    void probeStorageAndNetworkStage();

    bool m_fullScreen = false;
    int m_stage = 0;
    InstallContext m_context;

    QTimer m_animTimer;
    QElapsedTimer m_clock;

    SplashLogoCanvas* m_logoCanvas = nullptr;
    QLabel* m_mainMessageLabel = nullptr;
    QLabel* m_detailStatusLabel = nullptr;
    QProgressBar* m_progressBar = nullptr;
};
