#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QString>
#include <QVector>
#include "PackageTypes.h"

class QNetworkAccessManager;
class QNetworkReply;

class MirrorClient : public QObject {
    Q_OBJECT

public:
    explicit MirrorClient(QObject* parent = nullptr);
    ~MirrorClient() override;

    void fetchPackageIndex(const QString& mirrorBaseUrl);
    void cancel();
    bool isBusy() const;

    static QVector<SlackPackageInfo> parsePackagesTxt(const QByteArray& rawData);

signals:
    void downloadProgress(qint64 bytesReceived, qint64 bytesTotal);
    void indexReady(const QVector<SlackPackageInfo>& packages, qint64 elapsedMs);
    void indexError(const QString& errorMessage);

private slots:
    void onReplyFinished();

private:
    QNetworkAccessManager* m_nam = nullptr;
    QNetworkReply* m_activeReply = nullptr;
    QElapsedTimer m_timer;
};
