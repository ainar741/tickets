#include <QCryptographicHash>
#include <QJsonArray>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include "asset_store.h"
#include "fake_server.h"

// The disk cache of the bank's images and fonts (data-model.md, "Asset
// cache"), against a local fake server.
class tst_asset_store : public QObject
{
    Q_OBJECT

    static QString sha(const QByteArray &b)
    {
        return QString::fromLatin1(QCryptographicHash::hash(b, QCryptographicHash::Sha256).toHex());
    }

    static QJsonObject live_with(const QList<std::pair<int, QString>> &assets)
    {
        QJsonArray list;
        for (const auto &[id, s] : assets)
            list << QJsonObject{{QStringLiteral("id"), id}, {QStringLiteral("kind"), QStringLiteral("logo")},
                                {QStringLiteral("sha256"), s}};
        return QJsonObject{{QStringLiteral("assets"), list}};
    }

private slots:
    void downloads_verifies_and_keeps_the_file()
    {
        QTemporaryDir dir;
        fake_server server;
        const QByteArray logo("logo bytes");
        server.set(QStringLiteral("/assets/7/file"), 200, logo);
        asset_store store(server.url(), dir.path());
        QSignalSpy ready(&store, &asset_store::ready);
        const QJsonObject live = live_with({{7, sha(logo)}});

        QVERIFY(store.path_for(7).isEmpty());
        store.want(live, {7});
        QVERIFY(ready.wait(5000));
        QCOMPARE(ready.first().first().toString(), sha(logo));
        QCOMPARE(store.path_for(7), dir.filePath(sha(logo)));
        QFile f(store.path_for(7));
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(f.readAll(), logo);
        QVERIFY(!QFile::exists(dir.filePath(sha(logo) + QStringLiteral(".part"))));

        // A new store on the same folder (a restart) has it without downloading.
        asset_store again(server.url(), dir.path());
        again.want(live, {7});
        QCOMPARE(again.path_for(7), dir.filePath(sha(logo)));
        QTest::qWait(100);
        QCOMPARE(server.hits(QStringLiteral("/assets/7/file")), 1);
    }

    void a_wrong_checksum_is_never_used_and_retried()
    {
        QTemporaryDir dir;
        fake_server server;
        const QByteArray good("the real logo");
        server.set(QStringLiteral("/assets/7/file"),
                   {fake_server::answer_t{200, QByteArray("tampered")}, fake_server::answer_t{200, good}});
        asset_store store(server.url(), dir.path());
        store.set_retry_delays(50, 200);
        QSignalSpy ready(&store, &asset_store::ready);
        store.want(live_with({{7, sha(good)}}), {7});
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("asset 7: sha256 .* not used")));
        QVERIFY(ready.wait(5000));
        QCOMPARE(server.hits(QStringLiteral("/assets/7/file")), 2);
        QCOMPARE(QDir(dir.path()).entryList(QDir::Files), QStringList{sha(good)});
    }

    void a_server_error_is_retried()
    {
        QTemporaryDir dir;
        fake_server server;
        const QByteArray logo("logo");
        server.set(QStringLiteral("/assets/7/file"),
                   {fake_server::answer_t{500, QByteArray("{}")}, fake_server::answer_t{200, logo}});
        asset_store store(server.url(), dir.path());
        store.set_retry_delays(50, 200);
        QSignalSpy ready(&store, &asset_store::ready);
        store.want(live_with({{7, sha(logo)}}), {7});
        QVERIFY(ready.wait(5000));
        QVERIFY(!store.path_for(7).isEmpty());
    }

    void files_no_longer_wanted_are_deleted()
    {
        QTemporaryDir dir;
        fake_server server;
        const QByteArray old_logo("old"), new_logo("new");
        server.set(QStringLiteral("/assets/7/file"), 200, old_logo);
        server.set(QStringLiteral("/assets/8/file"), 200, new_logo);
        asset_store store(server.url(), dir.path());
        QSignalSpy ready(&store, &asset_store::ready);
        store.want(live_with({{7, sha(old_logo)}}), {7});
        QVERIFY(ready.wait(5000));

        // A file that is not a cache file stays.
        QFile other(dir.filePath(QStringLiteral("notes.txt")));
        QVERIFY(other.open(QIODevice::WriteOnly));
        other.close();

        store.want(live_with({{7, sha(old_logo)}, {8, sha(new_logo)}}), {8});
        QVERIFY(ready.wait(5000));
        QVERIFY(!QFile::exists(dir.filePath(sha(old_logo))));
        QVERIFY(QFile::exists(dir.filePath(sha(new_logo))));
        QVERIFY(QFile::exists(dir.filePath(QStringLiteral("notes.txt"))));
    }

    void fetch_reads_the_cache_or_downloads()
    {
        QTemporaryDir dir;
        fake_server server;
        const QByteArray logo("ticket logo");
        server.set(QStringLiteral("/assets/7/file"), 200, logo);
        asset_store store(server.url(), dir.path());
        const QJsonObject live = live_with({{7, sha(logo)}});
        QByteArray got;
        bool done = false;
        store.fetch(live, 7, [&](const QByteArray &b) { got = b; done = true; });
        QTRY_VERIFY_WITH_TIMEOUT(done, 5000);
        QCOMPARE(got, logo);

        server.set(QStringLiteral("/assets/7/file"), 404, "{}");
        done = false;
        store.fetch(live, 7, [&](const QByteArray &b) { got = b; done = true; });
        QVERIFY(done); // from disk, at once
        QCOMPARE(got, logo);

        done = false;
        store.fetch(live, 99, [&](const QByteArray &b) { got = b; done = true; });
        QVERIFY(done);
        QVERIFY(got.isEmpty());
    }

    void the_cache_folder_can_be_set_for_tests()
    {
        QTemporaryDir dir;
        qputenv("BQ_KIOSK_CACHE", dir.path().toUtf8());
        QCOMPARE(asset_store::default_dir(), dir.path());
        qunsetenv("BQ_KIOSK_CACHE");
    }
};

QTEST_GUILESS_MAIN(tst_asset_store)
#include "tst_asset_store.moc"
