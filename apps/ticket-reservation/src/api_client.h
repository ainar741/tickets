#pragma once

#include <QByteArray>
#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QTimer>
#include <functional>

class QNetworkAccessManager;
class asset_store;
class QNetworkReply;

// The kiosk's view of the Go API (contracts/README.md §2): it listens to
// GET /events and reads GET /live?client=kiosk again on connect and after
// each event (several events in a row are read once). It also reads the
// branch status (opening hours pass with time, not with events) every
// minute, issues tickets and downloads asset files. The last good /live and
// status are saved to <data dir>/state.json and shown at the next start
// while the server cannot be reached (specs/003-kiosk, US4).
class api_client : public QObject
{
    Q_OBJECT

public:
    // branch_id 0: the only branch of the server.
    api_client(const QString &server, int branch_id, QObject *parent = nullptr);

    // Shows the saved state (if any) at once, offline, then connects.
    void start();

    // Where state.json is kept. Default: $BQ_KIOSK_DATA, else the app's data
    // folder (the one holding the wizard's flag).
    void set_data_dir(const QString &dir) { m_data_dir = dir; }
    static QString default_data_dir();

    const QJsonObject &live() const { return m_live; }
    const QJsonObject &status() const { return m_status; }
    bool online() const { return m_online; }
    int branch_id() const { return m_branch_id; }

    // Result of POST /tickets: the ticket (http 201), or the error code of
    // the answer ("branch_closed", "daily_limit_reached"...; "offline" when
    // the server can't be reached).
    struct issue_result {
        bool ok = false;
        QJsonObject ticket;
        QString error_code;
        QJsonObject error_details;
    };
    void issue_ticket(int service_id, int priority_category_id, const QString &lang,
                      std::function<void(const issue_result &)> done);

    // GET /assets/{id}/file, from the disk cache (asset_store) or downloaded
    // and verified first. done gets the bytes (empty on failure).
    void fetch_asset(int asset_id, std::function<void(const QByteArray &)> done);

    // The bank's images and fonts on disk.
    asset_store *assets() const { return m_assets; }

signals:
    void live_changed();
    void status_changed();
    void online_changed(bool online);

private:
    void connect_events();
    void schedule_reconnect();
    void read_live();
    void read_status();
    void find_branch();
    void set_online(bool online);
    void load_state();
    void save_state();
    QNetworkReply *get(const QString &path);

    QString m_server;
    int m_branch_id;
    QNetworkAccessManager *m_net;
    QNetworkReply *m_events = nullptr;
    QByteArray m_events_buffer;
    QTimer m_read_soon;      // one /live read for a burst of events
    QTimer m_silence;        // no byte for 45 s: the stream is lost
    QTimer m_reconnect;
    QTimer m_status_timer;
    int m_backoff_ms = 1000;
    QTimer m_live_retry;     // a failed /live read, while the stream stays open
    int m_live_backoff_ms = 1000;
    QString m_data_dir;
    bool m_online = false;
    QJsonObject m_live;
    QJsonObject m_status;
    asset_store *m_assets;
};
