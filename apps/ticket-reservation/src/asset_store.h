#pragma once

#include <QDir>
#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QSet>
#include <functional>

class QNetworkAccessManager;
class QTimer;

// The bank's images and fonts on disk, so they survive a restart without the
// server (specs/003-kiosk/data-model.md, "Asset cache"). A file is kept as
// <dir>/<sha256>, downloaded from GET /assets/{id}/file into <sha256>.part
// and renamed only when its sha256 matches the one /live announces; a wrong
// or failed download is retried with a delay growing from 1 s to 30 s.
class asset_store : public QObject
{
    Q_OBJECT

public:
    // dir: empty for $BQ_KIOSK_CACHE, else the app's cache folder.
    asset_store(const QString &server, const QString &dir = {}, QObject *parent = nullptr);

    static QString default_dir();

    // The assets wanted now: ids looked up in live's assets[] for their
    // sha256. Missing ones are downloaded; cached files no longer wanted are
    // deleted.
    void want(const QJsonObject &live, const QList<int> &ids);

    // The local file of an asset id (from the last want()), empty until it
    // is downloaded and verified.
    QString path_for(int asset_id) const;
    QString path_for_sha(const QString &sha) const;
    bool has(const QString &sha) const;

    // The bytes of an asset, from the cache or downloaded first (empty on
    // failure). For the printed ticket's logo.
    void fetch(const QJsonObject &live, int asset_id, std::function<void(const QByteArray &)> done);

    void set_retry_delays(int first_ms, int max_ms) { m_retry_first = first_ms; m_retry_max = max_ms; }

signals:
    void ready(const QString &sha);

private:
    static QString sha_of(const QJsonObject &live, int asset_id);
    void download(int asset_id, const QString &sha);
    void retry_later(int asset_id, const QString &sha);

    QString m_server;
    QDir m_dir;
    QNetworkAccessManager *m_net;
    QHash<int, QString> m_sha_by_id;       // the last want()
    QSet<QString> m_downloading;
    QHash<QString, int> m_delay_ms;        // sha -> next retry delay
    QHash<QString, QList<std::function<void(const QByteArray &)>>> m_waiting; // fetch() callers
    int m_retry_first = 1000;
    int m_retry_max = 30000;
};
