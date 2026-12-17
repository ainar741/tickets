// The cases marked "live API" run against a running Go API (BQ_API_URL, e.g.
// http://127.0.0.1:8080) with at least one active service, and are skipped
// without it. The others use a local fake server (fake_server.h).
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include "api_client.h"
#include "fake_server.h"
#include "fixtures.h"

class tst_api_client : public QObject
{
    Q_OBJECT

    QString m_url = qEnvironmentVariable("BQ_API_URL");
    QTemporaryDir m_home; // state.json and the asset cache of the tests, never the user's

    static QByteArray json(const QJsonObject &o) { return QJsonDocument(o).toJson(QJsonDocument::Compact); }

    // A fake server with a branch, its status and a /live answer.
    static void serve(fake_server &server, const QList<fake_server::answer_t> &live)
    {
        server.set(QStringLiteral("/live"), live);
        server.set(QStringLiteral("/branches/1/status"), 200, json(status_fixture(true)));
    }

    static void write_state(const QString &dir, const QByteArray &content)
    {
        QFile f(dir + QStringLiteral("/state.json"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(content);
    }

private slots:
    void initTestCase()
    {
        qputenv("BQ_KIOSK_DATA", m_home.filePath(QStringLiteral("data")).toUtf8());
        qputenv("BQ_KIOSK_CACHE", m_home.filePath(QStringLiteral("cache")).toUtf8());
    }

    void the_last_state_shows_without_the_server()
    {
        QTemporaryDir dir;
        write_state(dir.path(), json(QJsonObject{{QStringLiteral("version"), 1},
                                                 {QStringLiteral("live"), kiosk_live_fixture()},
                                                 {QStringLiteral("status"), status_fixture(false)}}));
        api_client api(QStringLiteral("http://127.0.0.1:1"), 1);
        api.set_data_dir(dir.path());
        QSignalSpy live(&api, &api_client::live_changed);
        QSignalSpy status(&api, &api_client::status_changed);
        api.start();
        QCOMPARE(live.count(), 1);
        QCOMPARE(status.count(), 1);
        QCOMPARE(api.live(), kiosk_live_fixture());
        QCOMPARE(api.status().value(QLatin1String("open")).toBool(), false);
        QVERIFY(!api.online());
    }

    void a_bad_saved_state_is_ignored_data()
    {
        QTest::addColumn<QByteArray>("content");
        QTest::newRow("not json") << QByteArray("{{{");
        QTest::newRow("other version") << json(QJsonObject{{QStringLiteral("version"), 2},
                                                           {QStringLiteral("live"), kiosk_live_fixture()}});
        QTest::newRow("no live") << json(QJsonObject{{QStringLiteral("version"), 1}});
    }

    void a_bad_saved_state_is_ignored()
    {
        QFETCH(QByteArray, content);
        QTemporaryDir dir;
        write_state(dir.path(), content);
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("is not a saved state; ignored")));
        api_client api(QStringLiteral("http://127.0.0.1:1"), 1);
        api.set_data_dir(dir.path());
        QSignalSpy live(&api, &api_client::live_changed);
        api.start();
        QCOMPARE(live.count(), 0);
        QVERIFY(api.live().isEmpty());
    }

    void each_good_read_is_saved()
    {
        QTemporaryDir dir;
        fake_server server;
        serve(server, {fake_server::answer_t{200, json(kiosk_live_fixture())}});
        api_client api(server.url(), 1);
        api.set_data_dir(dir.path());
        QSignalSpy live(&api, &api_client::live_changed);
        api.start();
        QVERIFY(live.wait(5000));
        QVERIFY(api.online());
        QTRY_VERIFY_WITH_TIMEOUT(!api.status().isEmpty(), 5000); // the status is read after /live

        api_client after_restart(QStringLiteral("http://127.0.0.1:1"), 1);
        after_restart.set_data_dir(dir.path());
        after_restart.start();
        QCOMPARE(after_restart.live(), kiosk_live_fixture());
        QCOMPARE(after_restart.status(), status_fixture(true));
    }

    void a_failed_live_read_is_retried_without_an_event()
    {
        // FR-054: the event stream stays open, /live answers 500 once.
        QTemporaryDir dir;
        fake_server server;
        serve(server, {fake_server::answer_t{500, QByteArray(R"({"error":{"code":"internal_error"}})")},
                       fake_server::answer_t{200, json(kiosk_live_fixture())}});
        api_client api(server.url(), 1);
        api.set_data_dir(dir.path());
        QSignalSpy live(&api, &api_client::live_changed);
        api.start();
        QTRY_COMPARE_WITH_TIMEOUT(server.hits(QStringLiteral("/live")), 1, 5000);
        QVERIFY(!api.online());
        QVERIFY(live.wait(5000)); // the retry, after 1 s
        QVERIFY(api.online());
        QCOMPARE(server.hits(QStringLiteral("/live")), 2);
        QCOMPARE(server.hits(QStringLiteral("/events")), 1); // no reconnect needed
    }

    void reads_live_and_issues_a_ticket() // live API
    {
        if (m_url.isEmpty())
            QSKIP("BQ_API_URL not set");
        api_client api(m_url, 0);
        QSignalSpy live(&api, &api_client::live_changed);
        api.start();
        QVERIFY(live.wait(10000));
        QVERIFY(api.online());
        QVERIFY(api.branch_id() > 0);
        const QJsonArray services = api.live().value(QLatin1String("services")).toArray();
        QVERIFY(!services.isEmpty());
        QVERIFY(api.live().contains(QLatin1String("server_time")));

        const int service_id = services.first().toObject().value(QLatin1String("id")).toInt();
        api_client::issue_result result;
        bool done = false;
        api.issue_ticket(service_id, 0, QStringLiteral("fr"), [&](const api_client::issue_result &r) {
            result = r;
            done = true;
        });
        QTRY_VERIFY_WITH_TIMEOUT(done, 10000);
        QVERIFY2(result.ok, qPrintable(result.error_code));
        QVERIFY(!result.ticket.value(QLatin1String("number")).toString().isEmpty());
        QVERIFY(result.ticket.value(QLatin1String("position")).isDouble());

        // The new ticket sends a "tickets" event: /live is read again.
        live.clear();
        QVERIFY(live.wait(10000));
    }

    void a_bad_service_is_an_error_code() // live API
    {
        if (m_url.isEmpty())
            QSKIP("BQ_API_URL not set");
        api_client api(m_url, 0);
        QSignalSpy live(&api, &api_client::live_changed);
        api.start();
        QVERIFY(live.wait(10000));
        api_client::issue_result result;
        bool done = false;
        api.issue_ticket(999999, 0, QStringLiteral("fr"), [&](const api_client::issue_result &r) {
            result = r;
            done = true;
        });
        QTRY_VERIFY_WITH_TIMEOUT(done, 10000);
        QVERIFY(!result.ok);
        QCOMPARE(result.error_code, QStringLiteral("validation_failed"));
    }

    void no_server_is_offline()
    {
        api_client api(QStringLiteral("http://127.0.0.1:1"), 1);
        api_client::issue_result result;
        bool done = false;
        api.issue_ticket(1, 0, QStringLiteral("fr"), [&](const api_client::issue_result &r) {
            result = r;
            done = true;
        });
        QTRY_VERIFY_WITH_TIMEOUT(done, 10000);
        QCOMPARE(result.error_code, QStringLiteral("offline"));
    }
};

QTEST_GUILESS_MAIN(tst_api_client)
#include "tst_api_client.moc"
