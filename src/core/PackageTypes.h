#pragma once

#include <QString>
#include <QVector>
#include <QtGlobal>

struct SlackPackageInfo {
    QString fileName;           // Ej: "bash-5.1.016-x86_64-1.txz"
    QString baseName;           // Ej: "bash"
    QString location;           // Ej: "./slackware64/a"
    QString series;             // Ej: "a", "ap", "d", "kde", "n", "x"
    qint64 compressedSizeKb = 0;
    qint64 uncompressedSizeKb = 0;
    QString summary;
};
