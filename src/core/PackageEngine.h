#pragma once

#include <QString>
#include <QStringList>
#include <QVector>
#include "InstallContext.h"
#include "PackageTypes.h"

struct PackageResolutionResult {
    QVector<SlackPackageInfo> packages;
    QStringList activeSeries;
    qint64 compressedKb = 0;
    qint64 uncompressedKb = 0;
};

class PackageEngine {
public:
    static PackageResolutionResult resolve(
        const QVector<SlackPackageInfo>& catalog,
        SystemProfile profile,
        const QStringList& desktopEnvironments,
        const QStringList& extraSeries = {});

    static QString formatKbSize(qint64 sizeKb);

private:
    static QStringList workstationCuratedXap();
    static QStringList serverMinimalXap();
};
