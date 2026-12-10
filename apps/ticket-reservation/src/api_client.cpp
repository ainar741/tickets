#include "api_client.h"

#include "asset_store.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QStandardPaths>
#include <QUrl>

namespace {
constexpr int k_read_delay_ms = 100;      // wait for the rest of a burst of events
constexpr int k_silence_ms = 45000;       // keep-alive comes every 25 s
constexpr int k_max_backoff_ms = 30000;
constexpr int k_status_interval_ms = 60000;
constexpr int k_request_timeout_ms = 10000;
}

api_client::api_client(const QString &server, int branch_id, QObject *parent)
    : QObject(parent)
    , m_server(server)
    , m_branch_id(branch_id)
    , m_net(new QNetworkAccessManager(this))
    , m_assets(new asset_store(server, {}, this))
{
    m_read_soon.setSingleShot(true);
    m_read_soon.setInterval(k_read_delay_ms);
    connect(&m_read_soon, &QTimer::timeout, this, &api_client::read_live);

    m_silence.setSingleShot(true);
    m_silence.setInterval(k_silence_ms);
    connect(&m_silence, &QTimer::timeout, this, [this] {
        if (m_events)
            m_events->abort(); // finished() reconnects
    });

    m_reconnect.setSingleShot(true);
    connect(&m_reconnect, &QTimer::timeout, this, &api_client::connect_events);

    m_live_retry.setSingleShot(true);
    connect(&m_live_retry, &QTimer::timeout, this, [this] {
        if (m_events) // else the reconnect reads /live anyway
            read_live();
    });

    m_data_dir = default_data_dir();

    m_status_timer.setInterval(k_status_interval_ms);
    connect(&m_status_timer, &QTimer::timeout, this, &api_client::read_status);
}

QString api_client::default_data_dir()
{
    if (qEnvironmentVariableIsSet("BQ_KIOSK_DATA"))
        return qEnvironmentVariable("BQ_KIOSK_DATA");
    // e.g. /home/kiosk/.local/share/ticket-reservation
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
}

void api_client::load_state()
{
    QFile f(m_data_dir + QStringLiteral("/state.json"));
    if (!f.open(QIODevice::ReadOnly))
        return;
    const QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
    const QJsonObject live = o.value(QLatin1String("live")).toObject();
    if (o.value(QLatin1String("version")).toInt() != 1 || live.isEmpty()) {
        qWarning("kiosk: %s is not a saved state; ignored", qPrintable(f.fileName()));
        return;
    }
    m_live = live;
    m_status = o.value(QLatin1String("status")).toObject();
    emit live_changed();
    emit status_changed();
}

void api_client::save_state()
{
    if (m_live.isEmpty())
        return;
    QDir().mkpath(m_data_dir);
    const QString path = m_data_dir + QStringLiteral("/state.json");
    const QJsonObject o{{QStringLiteral("version"), 1},
                        {QStringLiteral("saved_at"), m_live.value(QLatin1String("server_time"))},
                        {QStringLiteral("live"), m_live},
                        {QStringLiteral("status"), m_status}};
    // Written aside and renamed: a power cut never leaves half a file.
    QFile f(path + QStringLiteral(".tmp"));
    if (!f.open(QIODevice::WriteOnly) || f.write(QJsonDocument(o).toJson(QJsonDocument::Compact)) < 0 || !f.flush()) {
        qWarning("kiosk: cannot write %s", qPrintable(f.fileName()));
        return;
    }
    f.close();
    QFile::remove(path);
    if (!QFile::rename(f.fileName(), path))
        qWarning("kiosk: cannot write %s", qPrintable(path));
}

void api_client::start()
{
    load_state();
    m_status_timer.start();
    if (m_branch_id == 0)
        find_branch();
    else
        connect_events();
}

QNetworkReply *api_client::get(const QString &path)
{
    QNetworkRequest req(QUrl(m_server + path));
    req.setTransferTimeout(k_request_timeout_ms);
    return m_net->get(req);
}

void api_client::find_branch()
{
    QNetworkReply *reply = get(QStringLiteral("/branches"));
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        const QJsonArray items = QJsonDocument::fromJson(reply->readAll()).object().value(QLatin1String("items")).toArray();
        if (reply->error() != QNetworkReply::NoError || items.isEmpty()) {
            set_online(false);
            schedule_reconnect();
            return;
        }
        // Several branches on the server: the first one, unless kiosk.conf names one.
        m_branch_id = items.first().toObject().value(QLatin1String("id")).toInt();
        connect_events();
    });
}

void api_client::connect_events()
{
    if (m_branch_id == 0) {
        find_branch();
        return;
    }
    QNetworkRequest req(QUrl(m_server + QStringLiteral("/events")));
    req.setRawHeader("Accept", "text/event-stream");
    m_events = m_net->get(req);
    m_events_buffer.clear();
    m_silence.start();

    connect(m_events, &QNetworkReply::metaDataChanged, this, [this] {
        if (m_events->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() == 200) {
            m_backoff_ms = 1000;
            read_live(); // a (re)connect reads everything again
            read_status();
        }
    });
    connect(m_events, &QNetworkReply::readyRead, this, [this] {
        m_silence.start();
        m_events_buffer += m_events->readAll();
        qsizetype end;
        while ((end = m_events_buffer.indexOf("\n\n")) >= 0) {
            const QByteArray block = m_events_buffer.left(end);
            m_events_buffer.remove(0, end + 2);
            if (block.startsWith("event:"))
                m_read_soon.start(); // any table: the kiosk reads /live again
        }
    });
    connect(m_events, &QNetworkReply::finished, this, [this] {
        m_events->deleteLater();
        m_events = nullptr;
        m_silence.stop();
        set_online(false);
        schedule_reconnect();
    });
}

void api_client::schedule_reconnect()
{
    m_reconnect.start(m_backoff_ms);
    m_backoff_ms = qMin(m_backoff_ms * 2, k_max_backoff_ms);
}

void api_client::read_live()
{
    QNetworkReply *reply = get(QStringLiteral("/live?client=kiosk&branch_id=%1").arg(m_branch_id));
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        if (reply->error() != QNetworkReply::NoError || !doc.isObject()) {
            set_online(false);
            // The stream may stay open with no event for hours: read again
            // (FR-054), backing off like a reconnect.
            if (m_events) {
                m_live_retry.start(m_live_backoff_ms);
                m_live_backoff_ms = qMin(m_live_backoff_ms * 2, k_max_backoff_ms);
            }
            return;
        }
        m_live_backoff_ms = 1000;
        m_live_retry.stop();
        m_live = doc.object();
        save_state();
        set_online(true);
        emit live_changed();
    });
}

void api_client::read_status()
{
    if (m_branch_id == 0)
        return;
    QNetworkReply *reply = get(QStringLiteral("/branches/%1/status").arg(m_branch_id));
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        if (reply->error() == QNetworkReply::NoError && doc.isObject()) {
            m_status = doc.object();
            save_state();
            emit status_changed();
        }
    });
}

void api_client::set_online(bool online)
{
    if (online == m_online)
        return;
    m_online = online;
    emit online_changed(online);
}

void api_client::issue_ticket(int service_id, int priority_category_id, const QString &lang,
                              std::function<void(const issue_result &)> done)
{
    QJsonObject body{{QStringLiteral("branch_id"), m_branch_id}, {QStringLiteral("service_id"), service_id},
                     {QStringLiteral("lang"), lang}};
    if (priority_category_id > 0)
        body.insert(QStringLiteral("priority_category_id"), priority_category_id);
    QNetworkRequest req(QUrl(m_server + QStringLiteral("/tickets")));
    req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    req.setTransferTimeout(k_request_timeout_ms);
    QNetworkReply *reply = m_net->post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [reply, done] {
        reply->deleteLater();
        const int http = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QJsonObject o = QJsonDocument::fromJson(reply->readAll()).object();
        issue_result r;
        if (http == 201) {
            r.ok = true;
            r.ticket = o;
        } else if (http == 0) {
            r.error_code = QStringLiteral("offline");
        } else {
            const QJsonObject err = o.value(QLatin1String("error")).toObject();
            r.error_code = err.value(QLatin1String("code")).toString(QStringLiteral("unknown"));
            r.error_details = err.value(QLatin1String("details")).toObject();
        }
        done(r);
    });
}

void api_client::fetch_asset(int asset_id, std::function<void(const QByteArray &)> done)
{
    m_assets->fetch(m_live, asset_id, std::move(done));
}
