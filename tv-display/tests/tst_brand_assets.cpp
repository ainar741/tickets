// The bank's files on the TV (004 data-model §3, research R7): logo, background and fonts
// come from a brand cache of their own, filled by sha256 like the ads, and become the
// tv_app properties the screen draws with.
#include <QDir>
#include <QFile>
#include <QImage>
#include <QJsonDocument>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include "announcer.h"
#include "statestore.h"
#include "tvapp.h"

static QJsonObject fixture(const char *name)
{
    QFile f(QStringLiteral(BQTV_FIXTURES "/") + QLatin1String(name));
    if (!f.open(QIODevice::ReadOnly))
        qFatal("missing fixture %s", name);
    return QJsonDocument::fromJson(f.readAll()).object();
}

static QString sha(int byte) { return QString::number(byte, 16).repeated(32); }

class test_brand_assets : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    config_t m_config;

    QString brand_file(int byte) const { return m_config.cache_dir + QStringLiteral("/brand/") + sha(byte); }

private slots:
    void init()
    {
        QVERIFY(m_dir.isValid());
        QDir(m_dir.path()).removeRecursively();
        QDir().mkpath(m_dir.path());
        m_config = {};
        m_config.server_url = QUrl(QStringLiteral("http://127.0.0.1:9")); // never asked: the cache is seeded
        m_config.display_key = QStringLiteral("tv-test");
        m_config.cache_dir = m_dir.filePath(QStringLiteral("cache"));
        m_config.data_dir = m_dir.filePath(QStringLiteral("data"));
        m_config.voice_dir = m_dir.filePath(QStringLiteral("voice"));

        // The four brand files of the fixtures, already downloaded and verified.
        QDir().mkpath(m_config.cache_dir + QStringLiteral("/brand"));
        QImage logo(64, 32, QImage::Format_RGB32);
        logo.fill(Qt::green);
        QVERIFY(logo.save(brand_file(0xa1), "PNG"));
        QVERIFY(logo.save(brand_file(0xa2), "PNG"));
        QVERIFY(QFile::copy(QStringLiteral(BQTV_LOOK_FONTS "/IBMPlexSans-Bold.ttf"), brand_file(0xa3)));
        QVERIFY(QFile::copy(QStringLiteral(BQTV_LOOK_FONTS "/IBMPlexSansArabic-Bold.ttf"), brand_file(0xa4)));
    }

    void the_brand_files_become_the_screens_look()
    {
        timed_clip_player player(1);
        tv_app tv(m_config, &player);
        tv.set_default_fonts(QStringLiteral("Default Latin"), QStringLiteral("Default Arabic"));
        QSignalSpy changed(&tv, &tv_app::brandChanged);
        tv.store()->apply_live(fixture("live-bna-light.json"), false);

        QCOMPARE(tv.logo_url(), QUrl::fromLocalFile(brand_file(0xa1)));
        QCOMPARE(tv.background_url(), QUrl::fromLocalFile(brand_file(0xa2)));
        QCOMPARE(tv.font_latin(), QStringLiteral("IBM Plex Sans"));
        QCOMPARE(tv.font_arabic(), QStringLiteral("IBM Plex Sans Arabic"));
        QVERIFY(changed.size() >= 1);
    }

    void without_bank_files_the_defaults_show()
    {
        timed_clip_player player(1);
        tv_app tv(m_config, &player);
        tv.set_default_fonts(QStringLiteral("Default Latin"), QStringLiteral("Default Arabic"));
        tv.store()->apply_live(fixture("live-default.json"), false);
        QVERIFY(tv.logo_url().isEmpty());
        QVERIFY(tv.background_url().isEmpty());
        QCOMPARE(tv.font_latin(), QStringLiteral("Default Latin"));
        QCOMPARE(tv.font_arabic(), QStringLiteral("Default Arabic"));
    }

    void a_file_not_downloaded_yet_shows_nothing()
    {
        QVERIFY(QFile::remove(brand_file(0xa1)));
        QVERIFY(QFile::remove(brand_file(0xa4)));
        timed_clip_player player(1);
        tv_app tv(m_config, &player);
        tv.set_default_fonts(QStringLiteral("Default Latin"), QStringLiteral("Default Arabic"));
        tv.store()->apply_live(fixture("live-bna-dark.json"), false);
        QVERIFY(tv.logo_url().isEmpty());
        QCOMPARE(tv.background_url(), QUrl::fromLocalFile(brand_file(0xa2)));
        QCOMPARE(tv.font_latin(), QStringLiteral("IBM Plex Sans"));
        QCOMPARE(tv.font_arabic(), QStringLiteral("Default Arabic")); // never the bank's Latin font
    }

    void an_unreadable_font_falls_back_to_the_default()
    {
        QFile broken(brand_file(0xa3));
        QVERIFY(broken.open(QIODevice::WriteOnly | QIODevice::Truncate));
        broken.write("not a font");
        broken.close();
        timed_clip_player player(1);
        tv_app tv(m_config, &player);
        tv.set_default_fonts(QStringLiteral("Default Latin"), QStringLiteral("Default Arabic"));
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("unreadable font")));
        tv.store()->apply_live(fixture("live-bna-light.json"), false);
        QCOMPARE(tv.font_latin(), QStringLiteral("Default Latin"));
    }

    // The brand files live apart from the ads, so cleaning the ads never touches them; the
    // brand cache keeps only the files the look still uses.
    void the_brand_cache_keeps_what_the_look_uses()
    {
        timed_clip_player player(1);
        tv_app tv(m_config, &player);
        tv.store()->apply_live(fixture("live-bna-light.json"), false);
        QJsonObject live = fixture("live-bna-light.json");
        QJsonObject settings = live.value(QLatin1String("settings")).toObject();
        settings.insert(QStringLiteral("brand.background"), QJsonValue::Null);
        live.insert(QStringLiteral("settings"), settings);
        tv.store()->apply_live(live, false);
        QVERIFY(tv.background_url().isEmpty());
        QVERIFY(!QFile::exists(brand_file(0xa2)));
        QVERIFY(QFile::exists(brand_file(0xa1)));
        QVERIFY(QDir(m_config.cache_dir + QStringLiteral("/ads")).entryList(QDir::Files).isEmpty());
    }
};

QTEST_MAIN(test_brand_assets)
#include "tst_brand_assets.moc"
