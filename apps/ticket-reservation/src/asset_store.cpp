#include "asset_store.h"

#include <QCryptographicHash>
#include <QFile>
#include <QJsonArray>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTimer>

namespace {
constexpr int k_request_timeout_ms = 30000;

bool is_sha(const QString &s)
{
    static const QRegularExpression re(QStringLiteral("^[0-9a-f]{64}$"));
    return re.match(s).hasMatch();
}
} // namespace

asset_store::asset_store(const QString &server, const QString &dir, QObject *parent)
    : QObject(parent)
    , m_server(server)
    , m_dir(dir.isEmpty() ? default_dir() : dir)
    , m_net(new QNetworkAccessManager(this))
{
    m_dir.mkpath(QStringLiteral("."));
}

QString asset_store::default_dir()
{
    if (qEnvironmentVariableIsSet("BQ_KIOSK_CACHE"))
        return qEnvironmentVariable("BQ_KIOSK_CACHE");
    // e.g. /home/kiosk/.cache/ticket-reservation/assets
    return QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + QStringLiteral("/assets");
}

QString asset_store::sha_of(const QJsonObject &live, int asset_id)
{
    for (const QJsonValue &a : live.value(QLatin1String("assets")).toArray())
        if (a.toObject().value(QLatin1String("id")).toInt() == asset_id) {
            const QString sha = a.toObject().value(QLatin1String("sha256")).toString().toLower();
            return is_sha(sha) ? sha : QString();
        }
    return {};
}

bool asset_store::has(const QString &sha) const
{
    return is_sha(sha) && QFile::exists(m_dir.filePath(sha));
}

QString asset_store::path_for_sha(const QString &sha) const
{
    return has(sha) ? m_dir.filePath(sha) : QString();
}

QString asset_store::path_for(int asset_id) const
{
    return path_for_sha(m_sha_by_id.value(asset_id));
}

void asset_store::want(const QJsonObject &live, const QList<int> &ids)
{
    m_sha_by_id.clear();
    QSet<QString> keep;
    for (int id : ids) {
        const QString sha = sha_of(live, id);
        if (sha.isEmpty())
            continue;
        m_sha_by_id.insert(id, sha);
        keep.insert(sha);
        if (!has(sha))
            download(id, sha);
    }
    // Files nobody wants any more (an old logo...). Only cache files: named
    // by a sha256, or a leftover .part.
    for (const QString &name : m_dir.entryList(QDir::Files)) {
        const QString base = name.endsWith(QLatin1String(".part")) ? name.chopped(5) : name;
        if (is_sha(base) && !keep.contains(base) && !m_downloading.contains(base))
            m_dir.remove(name);
    }
}

void asset_store::download(int asset_id, const QString &sha)
{
    if (m_downloading.contains(sha))
        return;
    m_downloading.insert(sha);
    QNetworkRequest req(QUrl(m_server + QStringLiteral("/assets/%1/file").arg(asset_id)));
    req.setTransferTimeout(k_request_timeout_ms);
    QNetworkReply *reply = m_net->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, asset_id, sha] {
        reply->deleteLater();
        m_downloading.remove(sha);
        const QByteArray bytes = reply->error() == QNetworkReply::NoError ? reply->readAll() : QByteArray();
        const QString got = QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex());
        if (bytes.isEmpty() || got != sha) {
            if (!bytes.isEmpty())
                qWarning("asset %d: sha256 %s, expected %s; not used", asset_id, qPrintable(got), qPrintable(sha));
            retry_later(asset_id, sha);
            return;
        }
        // <sha>.part then rename: a crash never leaves a half file under the real name.
        const QString part = m_dir.filePath(sha + QStringLiteral(".part"));
        QFile file(part);
        const bool written = file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.flush();
        file.close();
        if (!written || !QFile::rename(part, m_dir.filePath(sha))) {
            QFile::remove(part);
            qWarning("asset %d: cannot write %s", asset_id, qPrintable(m_dir.filePath(sha)));
            retry_later(asset_id, sha);
            return;
        }
        m_delay_ms.remove(sha);
        for (const auto &done : m_waiting.take(sha))
            done(bytes);
        emit ready(sha);
    });
}

void asset_store::retry_later(int asset_id, const QString &sha)
{
    for (const auto &done : m_waiting.take(sha))
        done({});
    const int delay = m_delay_ms.value(sha, m_retry_first);
    m_delay_ms.insert(sha, qMin(delay * 2, m_retry_max));
    QTimer::singleShot(delay, this, [this, asset_id, sha] {
        // Only if it is still wanted.
        if (m_sha_by_id.value(asset_id) == sha && !has(sha))
            download(asset_id, sha);
    });
}

void asset_store::fetch(const QJsonObject &live, int asset_id, std::function<void(const QByteArray &)> done)
{
    const QString sha = sha_of(live, asset_id);
    if (sha.isEmpty()) {
        done({});
        return;
    }
    if (has(sha)) {
        QFile f(m_dir.filePath(sha));
        done(f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray());
        return;
    }
    m_waiting[sha] << done;
    download(asset_id, sha);
}
