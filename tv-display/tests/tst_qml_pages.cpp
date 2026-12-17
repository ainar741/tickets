// The TV screen itself (004 US2, research R9): BankQueue.Tv/Main on a tv_app fed with the
// three reference palettes, in every layout and at two screen sizes. Any QML warning fails;
// the panels must fit the screen and never overlap (FR-022); text colours follow
// look-rendering §3, whatever the palette.
#include <cmath>

#include <QColor>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QTest>
#include <QtQml/QQmlExtensionPlugin>

#include "announcer.h"
#include "look_fonts.h"
#include "statestore.h"
#include "tvapp.h"

Q_IMPORT_QML_PLUGIN(BankQueue_TvPlugin)
Q_IMPORT_QML_PLUGIN(BankQueue_LookPlugin)

static QJsonObject fixture(const QString &name)
{
    QFile f(QStringLiteral(BQTV_FIXTURES "/") + name);
    if (!f.open(QIODevice::ReadOnly))
        qFatal("missing fixture %s", qPrintable(name));
    return QJsonDocument::fromJson(f.readAll()).object();
}

// A recent call of service 1 at counter 2, `seconds_ago` before now.
static QJsonObject recent_call(int n, int seconds_ago)
{
    return { { QStringLiteral("ticket_id"), n },
             { QStringLiteral("number"), QStringLiteral("A%1").arg(n, 3, 10, QLatin1Char('0')) },
             { QStringLiteral("service_id"), 1 },
             { QStringLiteral("counter_id"), 2 },
             { QStringLiteral("counter_number"), 2 },
             { QStringLiteral("called_at"), QDateTime::currentDateTimeUtc().addSecs(-seconds_ago).toString(Qt::ISODateWithMs) },
             { QStringLiteral("recall"), false } };
}

class tst_qml_pages : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    timed_clip_player *m_player = nullptr;
    tv_app *m_tv = nullptr;
    QQmlApplicationEngine *m_engine = nullptr;

    QQuickWindow *window() const { return qobject_cast<QQuickWindow *>(m_engine->rootObjects().constFirst()); }

    static QQuickItem *find_in(QQuickItem *item, const QString &name)
    {
        if (item->objectName() == name)
            return item;
        for (QQuickItem *child : item->childItems())
            if (QQuickItem *found = find_in(child, name))
                return found;
        return nullptr;
    }
    QQuickItem *find(const QString &name) const { return find_in(window()->contentItem(), name); }

    // A palette fixture with this layout, two calls and a ticker text.
    static QJsonObject live(const QString &palette, const QString &layout, const QJsonArray &calls)
    {
        QJsonObject l = fixture(QStringLiteral("live-%1.json").arg(palette));
        QJsonObject s = l.value(QLatin1String("settings")).toObject();
        s.insert(QStringLiteral("display.layout"), layout);
        s.insert(QStringLiteral("display.ticker_text"),
                 QJsonObject{ { QStringLiteral("fr"), QStringLiteral("Bienvenue") }, { QStringLiteral("ar"), QStringLiteral("مرحبا") } });
        l.insert(QStringLiteral("settings"), s);
        l.insert(QStringLiteral("recent_calls"), calls);
        // As the server does: each queue carries its service's last call (the per-service rows).
        QJsonArray queues = l.value(QLatin1String("queues")).toArray();
        for (qsizetype i = 0; i < queues.size(); ++i) {
            QJsonObject q = queues.at(i).toObject();
            if (q.value(QLatin1String("service_id")).toInt() == 1 && !calls.isEmpty()) {
                q.insert(QStringLiteral("last_call"), calls.first());
                queues.replace(i, q);
            }
        }
        l.insert(QStringLiteral("queues"), queues);
        return l;
    }

    static QString theme(const QJsonObject &live, const char *key)
    {
        return live.value(QLatin1String("settings")).toObject().value(QLatin1String(key)).toString();
    }

    void settle() { QTest::qWait(60); }

    void show(int w, int h)
    {
        window()->resize(w, h);
        QTRY_COMPARE(window()->width(), w);
        settle();
    }

    QRectF scene_rect(QQuickItem *item) const { return item->mapRectToScene(QRectF(0, 0, item->width(), item->height())); }

    // The bank's files of the palette fixtures, as if already downloaded and verified. The
    // brand cache drops what the look no longer uses, so a palette without them empties it.
    void seed_brand()
    {
        const QString brand = m_dir.filePath(QStringLiteral("cache/brand")) + QLatin1Char('/');
        QDir().mkpath(brand);
        const auto copy = [](const QString &from, const QString &to) { return QFile::exists(to) || QFile::copy(from, to); };
        QImage img(240, 80, QImage::Format_RGB32);
        img.fill(Qt::white);
        QVERIFY(img.save(brand + QStringLiteral("a1").repeated(32), "PNG"));
        QVERIFY(img.save(brand + QStringLiteral("a2").repeated(32), "PNG"));
        QVERIFY(copy(QStringLiteral(BQTV_LOOK_FONTS "/IBMPlexSans-Medium.ttf"), brand + QStringLiteral("a3").repeated(32)));
        QVERIFY(copy(QStringLiteral(BQTV_LOOK_FONTS "/IBMPlexSansArabic-Medium.ttf"), brand + QStringLiteral("a4").repeated(32)));
    }

    void apply(const QJsonObject &l, bool announce = false)
    {
        seed_brand();
        m_tv->store()->apply_live(l, announce);
    }

private slots:
    void initTestCase() { QVERIFY(m_dir.isValid()); }

    void init()
    {
        // Any warning fails, except a missing sound server: build containers have none.
        QTest::failOnWarning(QRegularExpression(QStringLiteral("^(?!PulseAudioService: ).*")));
        config_t config;
        config.server_url = QUrl(QStringLiteral("http://127.0.0.1:9")); // never asked: start() is not called
        config.display_key = QStringLiteral("tv-test");
        config.cache_dir = m_dir.filePath(QStringLiteral("cache"));
        config.data_dir = m_dir.filePath(QStringLiteral("data"));
        config.voice_dir = m_dir.filePath(QStringLiteral("voice"));
        m_player = new timed_clip_player(1);
        m_tv = new tv_app(config, m_player);
        const look_fonts::families_t fonts = look_fonts::load_defaults();
        m_tv->set_default_fonts(fonts.latin, fonts.arabic);
        apply(live(QStringLiteral("default"), QStringLiteral("adsLeft"), {}));
        m_engine = new QQmlApplicationEngine;
        m_engine->rootContext()->setContextProperty(QStringLiteral("tv"), m_tv);
        m_engine->loadFromModule("BankQueue.Tv", "Main");
        QVERIFY(!m_engine->rootObjects().isEmpty());
        QVERIFY(QTest::qWaitForWindowExposed(window()));
    }

    void cleanup()
    {
        delete m_engine;
        delete m_tv;
        delete m_player;
    }

    void every_layout_fits_data()
    {
        QTest::addColumn<QString>("palette");
        QTest::addColumn<QString>("layout");
        QTest::addColumn<QSize>("size");
        for (const char *palette : { "default", "bna-light", "bna-dark" })
            for (const char *layout : { "adsLeft", "adsRight", "adsTop", "adsFullscreen", "callsOnly" })
                for (const QSize size : { QSize(1920, 1080), QSize(1280, 720) })
                    QTest::addRow("%s %s %dx%d", palette, layout, size.width(), size.height())
                        << QString::fromLatin1(palette) << QString::fromLatin1(layout) << size;
    }

    void every_layout_fits()
    {
        QFETCH(QString, palette);
        QFETCH(QString, layout);
        QFETCH(QSize, size);
        apply(live(palette, layout, { recent_call(2, 30), recent_call(1, 60) }));
        show(size.width(), size.height());
        const QRectF screen(0, 0, size.width(), size.height());

        // The screen's parts: inside the screen and side by side.
        QList<QQuickItem *> parts;
        for (const char *name : { "header", "ad_panel", "calls_panel", "ticker" })
            if (QQuickItem *item = find(QLatin1String(name)); item && item->isVisible())
                parts.append(item);
        QVERIFY(parts.size() >= 3);
        for (QQuickItem *a : parts) {
            QVERIFY2(screen.adjusted(-1, -1, 1, 1).contains(scene_rect(a)), qPrintable(a->objectName()));
            for (QQuickItem *b : parts)
                if (a != b)
                    QVERIFY2(!scene_rect(a).adjusted(1, 1, -1, -1).intersects(scene_rect(b)),
                             qPrintable(a->objectName() + QStringLiteral(" / ") + b->objectName()));
        }

        // Inside the calls panel: the current call, the recent calls and the waiting line.
        QQuickItem *panel = find(QStringLiteral("calls_panel"));
        if (!panel->isVisible())
            return;
        QList<QQuickItem *> inner;
        for (const char *name : { "current_call", "recent_list", "waiting" })
            if (QQuickItem *item = find(QLatin1String(name)); item && item->isVisible())
                inner.append(item);
        for (QQuickItem *a : inner) {
            QVERIFY2(scene_rect(panel).adjusted(-1, -1, 1, 1).contains(scene_rect(a)), qPrintable(a->objectName()));
            for (QQuickItem *b : inner)
                if (a != b)
                    QVERIFY2(!scene_rect(a).adjusted(1, 1, -1, -1).intersects(scene_rect(b)),
                             qPrintable(a->objectName() + QStringLiteral(" / ") + b->objectName()));
        }
    }

    void three_languages_fit_their_cards_data()
    {
        QTest::addColumn<QString>("layout");
        QTest::addColumn<QSize>("size");
        for (const char *layout : { "adsLeft", "adsRight", "adsTop", "callsOnly" })
            for (const QSize size : { QSize(1920, 1080), QSize(1280, 720) })
                QTest::addRow("%s %dx%d", layout, size.width(), size.height()) << QString::fromLatin1(layout) << size;
    }

    // Three languages under each other, large counts and long estimates: every service name
    // stays in its row, every tile's content in its tile, and the panel's parts stay apart.
    void three_languages_fit_their_cards()
    {
        QFETCH(QString, layout);
        QFETCH(QSize, size);
        QJsonObject l = live(QStringLiteral("default"), layout, { recent_call(2, 30), recent_call(1, 60) });
        QJsonObject s = l.value(QLatin1String("settings")).toObject();
        s.insert(QStringLiteral("display.languages"), QJsonArray{ QStringLiteral("ar"), QStringLiteral("en"), QStringLiteral("fr") });
        s.insert(QStringLiteral("display.language_mode"), QStringLiteral("sideBySide"));
        s.insert(QStringLiteral("display.show_waiting_count"), true);
        s.insert(QStringLiteral("display.show_estimated_wait"), true);
        l.insert(QStringLiteral("settings"), s);
        QJsonArray queues = l.value(QLatin1String("queues")).toArray();
        for (qsizetype i = 0; i < queues.size(); ++i) {
            QJsonObject q = queues.at(i).toObject();
            q.insert(QStringLiteral("waiting_count"), 128);
            q.insert(QStringLiteral("estimated_wait_sec"), 145 * 60);
            queues.replace(i, q);
        }
        l.insert(QStringLiteral("queues"), queues);
        apply(l);
        show(size.width(), size.height());

        const int services = int(queues.size());
        QVERIFY(services >= 4);
        const auto inside = [this](QQuickItem *outer, QQuickItem *inner) {
            return scene_rect(outer).adjusted(-0.5, -0.5, 0.5, 0.5).contains(scene_rect(inner));
        };
        for (int i = 0; i < services; ++i) {
            QQuickItem *row = find(QStringLiteral("call_row_%1").arg(i));
            QVERIFY(row);
            QQuickItem *name = find_in(row, QStringLiteral("row_name"));
            QVERIFY2(name->implicitHeight() <= row->height(), qPrintable(QStringLiteral("row %1").arg(i)));
            QVERIFY(scene_rect(name).right() <= scene_rect(find_in(row, QStringLiteral("row_number"))).left());
            QQuickItem *tile = find(QStringLiteral("waiting_tile_%1").arg(i));
            QVERIFY(tile);
            for (const char *part : { "tile_content", "tile_count", "tile_estimate" })
                QVERIFY2(inside(tile, find_in(tile, QLatin1String(part))), part);
        }
        QQuickItem *panel = find(QStringLiteral("calls_panel"));
        const QList<QQuickItem *> parts{ find(QStringLiteral("current_call")), find(QStringLiteral("recent_list")),
                                         find(QStringLiteral("waiting")) };
        for (QQuickItem *a : parts) {
            QVERIFY2(scene_rect(panel).adjusted(-1, -1, 1, 1).contains(scene_rect(a)), qPrintable(a->objectName()));
            for (QQuickItem *b : parts)
                if (a != b)
                    QVERIFY2(!scene_rect(a).adjusted(1, 1, -1, -1).intersects(scene_rect(b)),
                             qPrintable(a->objectName() + QStringLiteral(" / ") + b->objectName()));
        }
        if (const QString dir = qEnvironmentVariable("BQ_TEST_SHOTS"); !dir.isEmpty())
            window()->grabWindow().save(QStringLiteral("%1/%2-%3.png").arg(dir, layout).arg(size.width()));
    }

    void text_takes_the_banks_text_colours_data()
    {
        QTest::addColumn<QString>("palette");
        QTest::newRow("default") << QStringLiteral("default");
        QTest::newRow("bna-light") << QStringLiteral("bna-light");
        QTest::newRow("bna-dark") << QStringLiteral("bna-dark");
    }

    // look-rendering §3: the "recent calls" heading is the text colour, never the accent on the
    // primary; the counter number keeps the accent only where it is readable.
    void text_takes_the_banks_text_colours()
    {
        QFETCH(QString, palette);
        const QJsonObject l = live(palette, QStringLiteral("adsLeft"), { recent_call(1, 60) });
        apply(l);
        settle();
        QCOMPARE(find(QStringLiteral("recent_heading"))->property("color").value<QColor>(), QColor(theme(l, "theme.text")));
        QCOMPARE(find(QStringLiteral("branch_name"))->property("color").value<QColor>(), QColor(theme(l, "theme.text")));
        // Yellow on blue reads at 5:1; both BNA greens on green primaries do not reach 3:1.
        const QColor number = find(QStringLiteral("call_number"))->property("color").value<QColor>();
        if (palette == QLatin1String("default"))
            QCOMPARE(number, QColor(theme(l, "theme.accent")));
        else
            QCOMPARE(number, QColor(theme(l, "theme.text_on_primary")));
    }

    void the_called_ticket_uses_text_on_accent_data() { text_takes_the_banks_text_colours_data(); }

    void the_called_ticket_uses_text_on_accent()
    {
        QFETCH(QString, palette);
        apply(live(palette, QStringLiteral("adsLeft"), {}));
        const QJsonObject l = live(palette, QStringLiteral("adsLeft"), { recent_call(7, 0) });
        // No voice pack here: the call is shown without sound.
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("no voice pack for language")));
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("no voice pack for language")));
        apply(l, true); // a new call: announced and highlighted
        QTRY_VERIFY(m_tv->highlight());
        settle();
        const QColor on_accent(theme(l, "theme.text_on_accent"));
        QCOMPARE(find(QStringLiteral("call_number"))->property("color").value<QColor>(), on_accent);
        QCOMPARE(find(QStringLiteral("now_serving"))->property("color").value<QColor>(), on_accent);
        QQuickItem *row = find(QStringLiteral("call_row_0"));
        QVERIFY(row);
        QCOMPARE(find_in(row, QStringLiteral("row_number"))->property("color").value<QColor>(), on_accent);
    }

    // 005: the ticker band shows the bank's text, then each currency with its image and prices.
    void exchange_rates_scroll_in_the_ticker()
    {
        const auto rate = [](const char *currency, int unit, double buy, double sell, const QJsonValue &image) {
            return QJsonObject{ { QStringLiteral("currency"), QLatin1String(currency) }, { QStringLiteral("unit"), unit },
                                { QStringLiteral("buy"), buy }, { QStringLiteral("sell"), sell }, { QStringLiteral("image"), image } };
        };
        // The palette's logo stands for an uploaded currency image.
        QJsonObject l = live(QStringLiteral("bna-dark"), QStringLiteral("adsLeft"), {});
        QJsonObject s = l.value(QLatin1String("settings")).toObject();
        const QJsonValue uploaded = s.value(QLatin1String("brand.logo"));
        QVERIFY(uploaded.isDouble());
        s.insert(QStringLiteral("display.languages"), QJsonArray{ QStringLiteral("ar"), QStringLiteral("fr") });
        s.insert(QStringLiteral("display.ticker_text"), QJsonObject{ { QStringLiteral("fr"), QString() } });
        s.insert(QStringLiteral("exchange.show_rates"), true);
        s.insert(QStringLiteral("exchange.rates"),
                 QJsonArray{ rate("EUR", 1, 145.2, 147.8, QJsonValue::Null), rate("JPY", 100, 85.1234, 90, uploaded),
                             rate("XOF", 100, 22, 23.5, QJsonValue::Null) });
        l.insert(QStringLiteral("settings"), s);
        apply(l);
        show(1920, 1080);

        QQuickItem *ticker = find(QStringLiteral("ticker"));
        QVERIFY(ticker->isVisible()); // rates alone are enough
        const auto part = [this](int i, const char *name) {
            return find_in(find(QStringLiteral("ticker_rate_%1").arg(i)), QLatin1String(name));
        };
        QCOMPARE(part(0, "rate_image")->property("source").toUrl(), QUrl(QStringLiteral("qrc:/flags/EUR.png")));
        QTRY_VERIFY(part(0, "rate_image")->isVisible());
        QTRY_COMPARE(part(0, "rate_image")->property("status").toInt(), 1);
        QCOMPARE(part(0, "rate_currency")->property("text").toString(), QStringLiteral("EUR"));
        QCOMPARE(part(0, "rate_buy")->property("text").toString(), QStringLiteral("145.20"));
        QCOMPARE(part(0, "rate_sell")->property("text").toString(), QStringLiteral("147.80"));
        QCOMPARE(part(0, "buy_icon")->property("kind").toString(), QStringLiteral("buy"));
        QCOMPARE(part(0, "sell_icon")->property("kind").toString(), QStringLiteral("sell"));
        QVERIFY(part(1, "rate_image")->property("source").toUrl().isLocalFile());
        QCOMPARE(part(1, "rate_currency")->property("text").toString(), QStringLiteral("100 JPY"));
        QCOMPARE(part(1, "rate_buy")->property("text").toString(), QStringLiteral("85.1234"));
        QVERIFY(!part(2, "rate_image")->isVisible()); // no flag for it: the code alone

        // It starts outside on the right and moves left at once.
        QQuickItem *band = find(QStringLiteral("ticker_band"));
        QTRY_VERIFY(band->x() > ticker->width() / 2);
        const qreal before = band->x();
        QTRY_VERIFY(band->x() < before - 5);
        // While it enters, nothing is drawn right of the card (the last pixels of the window).
        const QRectF card = scene_rect(ticker);
        const QRect margin(int(card.right()) + 2, int(card.top()), window()->width() - int(card.right()) - 2, int(card.height()));
        const QImage empty = window()->grabWindow().copy(margin);
        for (int i = 0; i < 25; ++i) {
            QTest::qWait(100);
            QCOMPARE(window()->grabWindow().copy(margin), empty);
        }
        if (const QString dir = qEnvironmentVariable("BQ_TEST_SHOTS"); !dir.isEmpty()) {
            QTest::qWait(11000);
            window()->grabWindow().save(dir + QStringLiteral("/rates.png"));
        }

        // Switched off, with no text either: no band.
        s.insert(QStringLiteral("exchange.show_rates"), false);
        l.insert(QStringLiteral("settings"), s);
        apply(l);
        settle();
        QVERIFY(!ticker->isVisible());
    }

    // Every fixed label is the bank's wording, live, and every key the screen asks for exists.
    void labels_take_the_banks_wording()
    {
        QJsonObject l = live(QStringLiteral("default"), QStringLiteral("adsLeft"), {});
        QJsonObject texts;
        for (const char *key : { "tv.now_serving", "tv.recent_calls", "tv.waiting" })
            texts.insert(QLatin1String(key), QJsonObject{ { QStringLiteral("fr"), QLatin1String(key) + QStringLiteral(" !") } });
        l.insert(QStringLiteral("texts"), texts);
        apply(l);
        settle();
        const auto shown = [this](const char *item) {
            return find(QLatin1String(item))->property("texts").toMap().value(QStringLiteral("fr")).toString();
        };
        QCOMPARE(shown("now_serving"), QStringLiteral("tv.now_serving !"));
        QCOMPARE(shown("recent_heading"), QStringLiteral("tv.recent_calls !"));
        QCOMPARE(shown("waiting_heading"), QStringLiteral("tv.waiting !"));

        QDir qml(QStringLiteral(BQTV_FIXTURES "/../../qml"));
        const QRegularExpression used(QStringLiteral("tv\\.texts\\[\"([^\"]+)\"\\]"));
        int keys = 0;
        for (const QString &name : qml.entryList({ QStringLiteral("*.qml") })) {
            QFile f(qml.filePath(name));
            QVERIFY(f.open(QIODevice::ReadOnly));
            auto it = used.globalMatch(QString::fromUtf8(f.readAll()));
            for (; it.hasNext(); ++keys) {
                const QString key = it.next().captured(1);
                QVERIFY2(m_tv->texts().contains(key), qPrintable(name + QLatin1Char(' ') + key));
            }
        }
        QVERIFY(keys >= 10);
    }

    void the_banks_logo_and_background_show()
    {
        apply(live(QStringLiteral("bna-dark"), QStringLiteral("adsLeft"), {}));
        settle();
        for (const char *name : { "logo", "background" }) {
            QQuickItem *image = find(QLatin1String(name));
            QVERIFY2(image, name);
            QTRY_COMPARE(image->property("status").toInt(), 1); // Image.Ready
            QVERIFY2(image->isVisible(), name);
        }
        QCOMPARE(m_tv->font_latin(), QStringLiteral("IBM Plex Sans"));
    }

    void an_svg_logo_shows_sharp()
    {
        seed_brand();
        const QString sha = QStringLiteral("b7").repeated(32);
        QFile svg(m_dir.filePath(QStringLiteral("cache/brand/")) + sha);
        QVERIFY(svg.open(QIODevice::WriteOnly));
        svg.write("<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 20 10'><rect width='20' height='10' fill='red'/></svg>");
        svg.close();
        QJsonObject l = live(QStringLiteral("bna-dark"), QStringLiteral("adsLeft"), {});
        QJsonArray assets = l.value(QLatin1String("assets")).toArray();
        for (qsizetype i = 0; i < assets.size(); ++i) {
            QJsonObject asset = assets.at(i).toObject();
            if (asset.value(QLatin1String("sha256")).toString() == QStringLiteral("a1").repeated(32))
                asset.insert(QStringLiteral("sha256"), sha);
            assets.replace(i, asset);
        }
        l.insert(QStringLiteral("assets"), assets);
        m_tv->store()->apply_live(l, false);
        QQuickItem *logo = find(QStringLiteral("logo"));
        QTRY_VERIFY(logo->property("source").toString().endsWith(sha));
        QTRY_COMPARE(logo->property("status").toInt(), 1); // Image.Ready
        QCOMPARE(logo->implicitHeight(), std::ceil(logo->height())); // drawn at its size on screen
        QVERIFY(qAbs(logo->width() - 2 * logo->height()) < 1.5);
    }

    void the_connecting_screen_before_any_state()
    {
        delete m_engine;
        delete m_tv;
        config_t config;
        config.server_url = QUrl(QStringLiteral("http://127.0.0.1:9"));
        config.display_key = QStringLiteral("tv-new");
        config.cache_dir = m_dir.filePath(QStringLiteral("cache-new"));
        config.data_dir = m_dir.filePath(QStringLiteral("data-new"));
        m_tv = new tv_app(config, m_player);
        m_engine = new QQmlApplicationEngine;
        m_engine->rootContext()->setContextProperty(QStringLiteral("tv"), m_tv);
        m_engine->loadFromModule("BankQueue.Tv", "Main");
        QVERIFY(QTest::qWaitForWindowExposed(window()));
        QVERIFY(find(QStringLiteral("connecting"))->isVisible());
    }
};

QTEST_MAIN(tst_qml_pages)
#include "tst_qml_pages.moc"
