#include "ProfileIcons.h"

#include <QFile>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPen>

namespace {

QString customAssetPath(SystemProfile profile) {
    switch (profile) {
    case SystemProfile::Workstation:
        return QStringLiteral(":/icons/profile_workstation.png");
    case SystemProfile::Server:
        return QStringLiteral(":/icons/profile_server.png");
    case SystemProfile::PowerStation:
        return QStringLiteral(":/icons/profile_powerstation.png");
    case SystemProfile::Full:
        return QStringLiteral(":/icons/profile_full.png");
    }
    return {};
}

// 1. Workstation: Monitor panorámico + torre de escritorio + ventana multimedia/ofimática
void drawWorkstationIcon(QPainter& p, const QColor& primary, const QColor& accent, const QColor& surface) {
    // Torre de escritorio a la derecha
    QRectF tower(33.0, 12.0, 10.0, 26.0);
    p.setPen(QPen(primary, 1.8));
    p.setBrush(surface);
    p.drawRoundedRect(tower, 2.0, 2.0);

    // Detalles frontales de la torre (unidad óptica y botón encendido)
    p.drawLine(QPointF(35.5, 16.5), QPointF(40.5, 16.5));
    p.setPen(Qt::NoPen);
    p.setBrush(accent);
    p.drawEllipse(QPointF(38.0, 33.0), 1.5, 1.5);

    // Monitor principal a la izquierda
    QRectF monitor(5.0, 10.0, 25.0, 19.0);
    p.setPen(QPen(primary, 1.9));
    p.setBrush(surface);
    p.drawRoundedRect(monitor, 2.5, 2.5);

    // Pantalla interior con tarjeta de aplicación
    QRectF screen(7.5, 12.5, 20.0, 13.5);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(accent.red(), accent.green(), accent.blue(), 40));
    p.drawRect(screen);

    // Barra superior de ventana y símbolo multimedia/documento
    p.setBrush(accent);
    p.drawRect(QRectF(7.5, 12.5, 20.0, 3.0));
    p.drawRoundedRect(QRectF(10.0, 17.5, 8.0, 6.0), 1.0, 1.0);
    p.drawLine(QPointF(20.0, 18.5), QPointF(25.0, 18.5));
    p.drawLine(QPointF(20.0, 21.5), QPointF(24.0, 21.5));

    // Soporte y base del monitor
    p.setPen(QPen(primary, 2.0, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(17.5, 29.5), QPointF(17.5, 35.0));
    p.drawLine(QPointF(12.0, 36.0), QPointF(23.0, 36.0));
}

// 2. Server: Rack vertical de servidores con 3 nodos, bahías y LEDs de red activos
void drawServerIcon(QPainter& p, const QColor& primary, const QColor& accent, const QColor& surface) {
    // Chasis exterior del rack
    QRectF rack(10.0, 7.0, 28.0, 34.0);
    p.setPen(QPen(primary, 1.9));
    p.setBrush(surface);
    p.drawRoundedRect(rack, 3.0, 3.0);

    // 3 unidades de servidor apiladas
    for (int i = 0; i < 3; ++i) {
        const qreal y = 10.5 + (i * 9.5);
        QRectF unit(13.0, y, 22.0, 7.0);
        p.setPen(QPen(primary, 1.4));
        p.setBrush(QColor(accent.red(), accent.green(), accent.blue(), 28));
        p.drawRoundedRect(unit, 1.5, 1.5);

        // Ranuras de ventilación a la derecha
        p.setPen(QPen(primary, 1.4, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(26.0, y + 2.3), QPointF(32.0, y + 2.3));
        p.drawLine(QPointF(26.0, y + 4.7), QPointF(32.0, y + 4.7));

        // LEDs indicadores de actividad
        p.setPen(Qt::NoPen);
        p.setBrush(accent);
        p.drawEllipse(QPointF(16.2, y + 3.5), 1.4, 1.4);
        p.setBrush(QColor(16, 185, 129)); // Verde estado activo
        p.drawEllipse(QPointF(20.0, y + 3.5), 1.4, 1.4);
    }

    // Patas inferiores del rack
    p.setPen(QPen(primary, 2.2, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(14.0, 41.5), QPointF(14.0, 43.0));
    p.drawLine(QPointF(34.0, 41.5), QPointF(34.0, 43.0));
}

// 3. Power Station: Estación de trabajo de alto rendimiento + código </> + nodo servidor
void drawPowerStationIcon(QPainter& p, const QColor& primary, const QColor& accent, const QColor& surface) {
    // Monitor principal amplio de ingeniería/desarrollo
    QRectF monitor(5.0, 9.0, 27.0, 20.0);
    p.setPen(QPen(primary, 1.9));
    p.setBrush(surface);
    p.drawRoundedRect(monitor, 2.5, 2.5);

    // Fondo oscuro de terminal/IDE dentro del monitor
    QRectF screen(7.5, 11.5, 22.0, 15.0);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(15, 23, 42));
    p.drawRoundedRect(screen, 1.5, 1.5);

    // Símbolo de código "</>" en cian brillante
    p.setPen(QPen(QColor(56, 189, 248), 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    // '<'
    p.drawLine(QPointF(14.0, 16.0), QPointF(11.0, 19.0));
    p.drawLine(QPointF(11.0, 19.0), QPointF(14.0, 22.0));
    // '/'
    p.drawLine(QPointF(19.8, 15.2), QPointF(17.2, 22.8));
    // '>'
    p.drawLine(QPointF(23.0, 16.0), QPointF(26.0, 19.0));
    p.drawLine(QPointF(26.0, 19.0), QPointF(23.0, 22.0));

    // Base del monitor
    p.setPen(QPen(primary, 2.0, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(18.5, 29.5), QPointF(18.5, 35.0));
    p.drawLine(QPointF(12.5, 36.0), QPointF(24.5, 36.0));

    // Módulo servidor/estación lateral superpuesto a la derecha
    QRectF miniRack(30.0, 18.0, 13.0, 21.0);
    p.setPen(QPen(primary, 1.8));
    p.setBrush(surface);
    p.drawRoundedRect(miniRack, 2.0, 2.0);

    p.setPen(QPen(accent, 1.6, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(33.0, 23.0), QPointF(40.0, 23.0));
    p.drawLine(QPointF(33.0, 27.5), QPointF(40.0, 27.5));
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(16, 185, 129));
    p.drawEllipse(QPointF(36.5, 34.0), 1.6, 1.6);
}

// 4. Instalación Full: Paquete isométrico completo + insignia de verificación total
void drawFullInstallIcon(QPainter& p, const QColor& primary, const QColor& accent, const QColor& surface) {
    // Caja isométrica 3D representando el repositorio completo de paquetes .txz
    const QPointF top(22.0, 7.0);
    const QPointF right(37.0, 14.5);
    const QPointF bottom(22.0, 22.0);
    const QPointF left(7.0, 14.5);
    const QPointF bottomLow(22.0, 39.0);
    const QPointF leftLow(7.0, 31.0);
    const QPointF rightLow(37.0, 31.0);

    // Cara superior
    QPainterPath topFace;
    topFace.moveTo(top);
    topFace.lineTo(right);
    topFace.lineTo(bottom);
    topFace.lineTo(left);
    topFace.closeSubpath();

    // Cara izquierda
    QPainterPath leftFace;
    leftFace.moveTo(left);
    leftFace.lineTo(bottom);
    leftFace.lineTo(bottomLow);
    leftFace.lineTo(leftLow);
    leftFace.closeSubpath();

    // Cara derecha
    QPainterPath rightFace;
    rightFace.moveTo(bottom);
    rightFace.lineTo(right);
    rightFace.lineTo(rightLow);
    rightFace.lineTo(bottomLow);
    rightFace.closeSubpath();

    p.setPen(QPen(primary, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(QColor(accent.red(), accent.green(), accent.blue(), 45));
    p.drawPath(topFace);

    p.setBrush(surface);
    p.drawPath(leftFace);

    p.setBrush(QColor(accent.red(), accent.green(), accent.blue(), 25));
    p.drawPath(rightFace);

    // Cinta de sellado en la cara superior
    p.setPen(QPen(accent, 1.8, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(14.5, 10.8), QPointF(29.5, 18.2));

    // Insignia circular "100% / Full" en esquina inferior derecha
    const QPointF badgeCenter(35.5, 34.5);
    p.setPen(QPen(QColor(255, 255, 255), 1.8));
    p.setBrush(QColor(16, 185, 129));
    p.drawEllipse(badgeCenter, 8.0, 8.0);

    // Marca de verificación blanca
    p.setPen(QPen(Qt::white, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawLine(QPointF(32.0, 34.5), QPointF(34.5, 37.0));
    p.drawLine(QPointF(34.5, 37.0), QPointF(39.2, 32.0));
}

} // namespace

QPixmap ProfileIcons::pixmapForProfile(SystemProfile profile, int size, bool selected) {
    const QString customPath = customAssetPath(profile);
    if (!customPath.isEmpty() && QFile::exists(customPath)) {
        QPixmap custom(customPath);
        if (!custom.isNull()) {
            return custom.scaled(size, size, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        }
    }

    QPixmap pix(size, size);
    pix.fill(Qt::transparent);

    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);

    // Escalar lienzo lógico 48x48 al tamaño solicitado
    const qreal scale = static_cast<qreal>(size) / 48.0;
    p.scale(scale, scale);

    // Fondo suavizado del contenedor del icono
    QLinearGradient bgGrad(0.0, 0.0, 48.0, 48.0);
    if (selected) {
        bgGrad.setColorAt(0.0, QColor(219, 234, 254));
        bgGrad.setColorAt(1.0, QColor(191, 219, 254));
    } else {
        bgGrad.setColorAt(0.0, QColor(241, 245, 249));
        bgGrad.setColorAt(1.0, QColor(226, 232, 240));
    }

    p.setPen(QPen(selected ? QColor(37, 99, 235, 140) : QColor(203, 213, 225), 1.2));
    p.setBrush(bgGrad);
    p.drawRoundedRect(QRectF(1.0, 1.0, 46.0, 46.0), 10.0, 10.0);

    const QColor primary = selected ? QColor(30, 58, 138) : QColor(30, 41, 59);
    const QColor accent  = selected ? QColor(37, 99, 235) : QColor(2, 132, 199);
    const QColor surface = QColor(255, 255, 255);

    switch (profile) {
    case SystemProfile::Workstation:
        drawWorkstationIcon(p, primary, accent, surface);
        break;
    case SystemProfile::Server:
        drawServerIcon(p, primary, accent, surface);
        break;
    case SystemProfile::PowerStation:
        drawPowerStationIcon(p, primary, accent, surface);
        break;
    case SystemProfile::Full:
        drawFullInstallIcon(p, primary, accent, surface);
        break;
    }

    return pix;
}

QIcon ProfileIcons::iconForProfile(SystemProfile profile, int size) {
    QIcon icon;
    icon.addPixmap(pixmapForProfile(profile, size, false), QIcon::Normal, QIcon::Off);
    icon.addPixmap(pixmapForProfile(profile, size, true), QIcon::Normal, QIcon::On);
    icon.addPixmap(pixmapForProfile(profile, size, true), QIcon::Active, QIcon::On);
    return icon;
}
