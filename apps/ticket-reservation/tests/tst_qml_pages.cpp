#include <cmath>

#include <QColor>
#include <QImage>
#include <QJsonArray>
#include <QTemporaryDir>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickView>
#include <QTest>
#include <QtQml/QQmlExtensionPlugin>

#include "fixtures.h"
#include "kiosk_model.h"
#include "look_fonts.h"

Q_IMPORT_QML_PLUGIN(BankQueue_KioskPlugin)
Q_IMPORT_QML_PLUGIN(BankQueue_LookPlugin)

// Loads the kiosk screen (qml/Main.qml) on a model fed with fixtures and
// walks it through every page and template, in French and in Arabic. Any QML
// warning (a missing property, a binding to undefined...) fails the test.
class tst_qml_pages : public QObject
{
    Q_OBJECT

    kiosk_model *m_model = nullptr;
    QQuickView *m_view = nullptr;
    bool m_print_ok = true;

    // By objectName, through the visual item tree (Repeater delegates in a
    // Flickable are not QObject children of the page).
    static QQuickItem *find_in(QQuickItem *item, const QString &name)
    {
        if (item->objectName() == name)
            return item;
        for (QQuickItem *child : item->childItems())
            if (QQuickItem *found = find_in(child, name))
                return found;
        return nullptr;
    }
    QQuickItem *find(const QString &name) const { return find_in(m_view->rootObject(), name); }

    static QJsonObject live_with(const QString &key, const QJsonValue &value)
    {
        QJsonObject live = kiosk_live_fixture();
        QJsonObject settings = live.value(QLatin1String("settings")).toObject();
        settings.insert(key, value);
        live.insert(QStringLiteral("settings"), settings);
        return live;
    }

    void settle() { QTest::qWait(50); }

private slots:
    void init()
    {
        QTest::failOnWarning(QRegularExpression(QStringLiteral(".*")));
        m_print_ok = true;
        m_model = new kiosk_model;
        const look_fonts::families_t fonts = look_fonts::load_defaults();
        m_model->set_fonts(fonts.latin, fonts.arabic);
        m_model->set_durations({60000, 60000, 60000, 60000, 60000});
        m_model->set_issue_fn([](int, int, const QString &, std::function<void(const kiosk_model::issue_answer &)> done) {
            done({true, ticket_fixture(), {}});
        });
        m_model->set_print_fn([this](const QJsonObject &, std::function<void(bool)> done) { done(m_print_ok); });
        m_model->apply(kiosk_live_fixture(), status_fixture(true), true);
        m_view = new QQuickView;
        m_view->setResizeMode(QQuickView::SizeRootObjectToView); // as kiosk_view
        m_view->rootContext()->setContextProperty(QStringLiteral("kiosk"), m_model);
        m_view->loadFromModule("BankQueue.Kiosk", "Main");
        QCOMPARE(m_view->status(), QQuickView::Ready);
        m_view->resize(1280, 800);
        m_view->show();
        QVERIFY(QTest::qWaitForWindowExposed(m_view));
    }

    void cleanup()
    {
        delete m_view;
        delete m_model;
    }

    void every_page_in_both_directions_data()
    {
        QTest::addColumn<QString>("lang");
        QTest::newRow("fr") << QStringLiteral("fr");
        QTest::newRow("ar") << QStringLiteral("ar");
    }

    void every_page_in_both_directions()
    {
        QFETCH(QString, lang);
        m_model->choose_language(lang);
        settle();
        QVERIFY(find(QStringLiteral("service_A")));
        QVERIFY(find(QStringLiteral("lang_ar")));
        QVERIFY(!find(QStringLiteral("service_B"))); // inactive

        m_model->choose_service(3);
        settle();
        QCOMPARE(m_model->page(), QStringLiteral("category"));
        QVERIFY(find(QStringLiteral("priority_none")));
        QVERIFY(find(QStringLiteral("priority_2")));

        m_model->choose_category(0);
        settle();
        QCOMPARE(m_model->page(), QStringLiteral("result"));
        QCOMPARE(find(QStringLiteral("ticket_number"))->property("text").toString(), QStringLiteral("A007"));
        QVERIFY(find(QStringLiteral("ok"))->isVisible());
        m_model->ok();
        settle();
        QCOMPARE(m_model->page(), QStringLiteral("start"));
    }

    void a_failed_print_says_so()
    {
        m_print_ok = false;
        m_model->choose_service(5);
        m_model->choose_category(0);
        settle();
        QCOMPARE(find(QStringLiteral("print_status"))->property("text").toString(), m_model->t(QStringLiteral("kiosk.printer_error")));
    }

    void the_message_and_closed_pages()
    {
        m_model->apply(kiosk_live_fixture(), status_fixture(true), false);
        m_model->choose_service(3);
        settle();
        QCOMPARE(find(QStringLiteral("message"))->property("text").toString(), m_model->t(QStringLiteral("kiosk.offline")));
        m_model->ok();
        m_model->apply(kiosk_live_fixture(), status_fixture(false), true);
        settle();
        QCOMPARE(m_model->page(), QStringLiteral("closed"));
    }

    void arabic_mirrors_the_layout()
    {
        settle();
        const qreal a_fr = find(QStringLiteral("service_A"))->mapToScene({0, 0}).x();
        const qreal c_fr = find(QStringLiteral("service_C"))->mapToScene({0, 0}).x();
        QVERIFY(a_fr < c_fr); // first service on the left
        m_model->choose_language(QStringLiteral("ar"));
        settle();
        const qreal a_ar = find(QStringLiteral("service_A"))->mapToScene({0, 0}).x();
        const qreal c_ar = find(QStringLiteral("service_C"))->mapToScene({0, 0}).x();
        QVERIFY(a_ar > c_ar); // first service on the right
        // The language buttons follow the same order, mirrored.
        QVERIFY(find(QStringLiteral("lang_fr"))->mapToScene({0, 0}).x() > find(QStringLiteral("lang_en"))->mapToScene({0, 0}).x());
    }

    void one_language_shows_no_choice()
    {
        QJsonObject live = live_with(QStringLiteral("kiosk.languages"), QJsonArray{QStringLiteral("fr")});
        m_model->apply(live, status_fixture(true), true);
        settle();
        QVERIFY(!find(QStringLiteral("lang_fr")) || !find(QStringLiteral("lang_fr"))->isVisible());
    }

    void the_closed_page_offers_the_languages()
    {
        m_model->apply(kiosk_live_fixture(), status_fixture(false), true);
        settle();
        QCOMPARE(m_model->page(), QStringLiteral("closed"));
        QVERIFY(find(QStringLiteral("lang_ar")));
        m_model->choose_language(QStringLiteral("ar"));
        QCOMPARE(m_model->closed_text(), QStringLiteral("الوكالة مغلقة"));
    }

    void the_brand_logo_background_and_icons_show()
    {
        QTemporaryDir dir;
        QImage img(64, 32, QImage::Format_RGB32);
        img.fill(Qt::red);
        const QString png = dir.filePath(QStringLiteral("img"));
        QVERIFY(img.save(png, "PNG")); // no extension, as in the cache
        QJsonObject live = live_with(QStringLiteral("brand.background"), 11);
        m_model->set_asset_path_fn([png](int id) { return (id == 7 || id == 9 || id == 11) ? png : QString(); });
        m_model->apply(live, status_fixture(true), true);
        m_model->assets_changed();
        settle();
        QCOMPARE(find(QStringLiteral("brand_name"))->property("text").toString(), QStringLiteral("Banque Test"));
        for (const QString &name : {QStringLiteral("logo"), QStringLiteral("background")}) {
            QQuickItem *image = find(name);
            QVERIFY(image && image->isVisible());
            QTRY_COMPARE(image->property("status").toInt(), 1); // Image.Ready
        }
        // The cash desk's icon (asset 9) sits in its button.
        bool icon_ready = false;
        for (QQuickItem *child : find(QStringLiteral("service_A"))->findChildren<QQuickItem *>())
            if (child->property("source").toString().startsWith(QLatin1String("file:")))
                icon_ready = child->isVisible();
        QVERIFY(icon_ready);
    }

    void an_svg_logo_shows_sharp()
    {
        QTemporaryDir dir;
        QFile svg(dir.filePath(QStringLiteral("img"))); // no extension, as in the cache
        QVERIFY(svg.open(QIODevice::WriteOnly));
        svg.write("<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 20 10'><rect width='20' height='10' fill='red'/></svg>");
        svg.close();
        const QString path = svg.fileName();
        m_model->set_asset_path_fn([path](int id) { return id == 7 ? path : QString(); });
        m_model->apply(kiosk_live_fixture(), status_fixture(true), true);
        m_model->assets_changed();
        settle();
        QQuickItem *logo = find(QStringLiteral("logo"));
        QTRY_COMPARE(logo->property("status").toInt(), 1); // Image.Ready
        QCOMPARE(logo->implicitHeight(), std::ceil(logo->height())); // drawn at its size on screen
        QVERIFY(qAbs(logo->width() - 2 * logo->height()) < 1);
    }

    void the_offline_marker_follows_the_connection()
    {
        settle();
        QVERIFY(!find(QStringLiteral("offline_marker"))->isVisible());
        m_model->apply(kiosk_live_fixture(), status_fixture(true), false);
        settle();
        QVERIFY(find(QStringLiteral("offline_marker"))->isVisible());
        QVERIFY(find(QStringLiteral("service_A"))); // the last services stay
        m_model->apply(kiosk_live_fixture(), status_fixture(true), true);
        settle();
        QVERIFY(!find(QStringLiteral("offline_marker"))->isVisible());
    }

    void the_offline_text_is_the_banks_text_on_danger()
    {
        // Dark text on the dark palette's light red; white on the light palette's.
        for (const auto &[palette, color] : {std::pair("bna-dark", "#1A0505"), std::pair("bna-light", "#FFFFFF")}) {
            m_model->apply(live_with_theme(QString::fromLatin1(palette)), status_fixture(true), false);
            settle();
            QCOMPARE(find(QStringLiteral("offline_label"))->property("color").value<QColor>(), QColor(color));
        }
    }

    // 004 US3: every page in every look. Nothing warns (init), and what the customer
    // must read or touch stays on the screen.
    void every_look_data()
    {
        QTest::addColumn<QString>("palette");
        QTest::addColumn<QString>("gradient");
        QTest::addColumn<bool>("glass");
        QTest::addColumn<QString>("lang");
        for (const char *palette : {"default", "bna-light", "bna-dark"})
            for (const char *gradient : {"none", "linear", "radial"})
                for (const bool glass : {true, false})
                    for (const char *lang : {"fr", "ar"})
                        QTest::addRow("%s %s %s %s", palette, gradient, glass ? "glass" : "solid", lang)
                            << QString::fromLatin1(palette) << QString::fromLatin1(gradient) << glass << QString::fromLatin1(lang);
    }

    void every_look()
    {
        QFETCH(QString, palette);
        QFETCH(QString, gradient);
        QFETCH(bool, glass);
        QFETCH(QString, lang);
        const QJsonObject live = live_with_theme(palette, {{QStringLiteral("theme.gradient"), gradient},
                                                           {QStringLiteral("theme.glass"), glass},
                                                           {QStringLiteral("kiosk.default_language"), lang}});
        const auto fits = [this](const QString &name) {
            QQuickItem *item = find(name);
            return item && item->isVisible()
                && QRectF(0, 0, m_view->width(), m_view->height()).contains(item->mapRectToScene(QRectF(0, 0, item->width(), item->height())));
        };
        m_print_ok = false; // the fullest result page
        m_model->apply(live, status_fixture(true), true);
        settle();
        QVERIFY(fits(QStringLiteral("service_A")));
        QVERIFY(fits(QStringLiteral("lang_ar")));
        m_model->choose_service(3);
        settle();
        QVERIFY(fits(QStringLiteral("priority_none")));
        QVERIFY(fits(QStringLiteral("back")));
        m_model->choose_category(0);
        settle();
        QVERIFY(fits(QStringLiteral("result_card")));
        QVERIFY(fits(QStringLiteral("print_status")));
        QVERIFY(fits(QStringLiteral("ok")));
        m_model->ok();
        m_model->apply(live, status_fixture(true), false);
        m_model->choose_service(3);
        settle();
        QCOMPARE(m_model->page(), QStringLiteral("message"));
        QVERIFY(fits(QStringLiteral("message_card")));
        m_model->ok();
        m_model->apply(live, status_fixture(false), true);
        settle();
        QVERIFY(fits(QStringLiteral("closed_card")));
        m_model->apply(live, status_fixture(true), true);
        m_model->set_durations({60000, 60000, 60000, 60000, 20});
        m_model->touched();
        QTRY_COMPARE(m_model->page(), QStringLiteral("idle"));
        settle();
        QVERIFY(fits(QStringLiteral("idle_card")));
    }

    void the_result_fits_the_usual_screens_data()
    {
        QTest::addColumn<QSize>("size");
        for (const QSize size : {QSize(1024, 768), QSize(1280, 1024), QSize(1366, 768), QSize(1920, 1080), QSize(1080, 1920)})
            QTest::addRow("%dx%d", size.width(), size.height()) << size;
    }

    void the_result_fits_the_usual_screens()
    {
        QFETCH(QSize, size);
        m_view->resize(size);
        QTRY_COMPARE(m_view->rootObject()->size().toSize(), size);
        m_print_ok = false;
        for (const char *lang : {"fr", "ar"}) {
            m_model->choose_language(QString::fromLatin1(lang));
            m_model->choose_service(3);
            m_model->choose_category(0);
            settle();
            for (const char *name : {"result_card", "ok"}) {
                QQuickItem *item = find(QLatin1String(name));
                QVERIFY(item);
                const QRectF r = item->mapRectToScene(QRectF(0, 0, item->width(), item->height()));
                QVERIFY2(QRectF(QPointF(0, 0), size).contains(r),
                         qPrintable(QStringLiteral("%1 %2: y %3 to %4").arg(QLatin1String(lang), QLatin1String(name)).arg(r.top()).arg(r.bottom())));
            }
            m_model->ok();
        }
    }

    void the_ticket_number_stays_readable()
    {
        const auto number_color = [this](const QJsonObject &live) {
            m_model->apply(live, status_fixture(true), true);
            m_model->choose_service(3);
            m_model->choose_category(0);
            settle();
            const QColor c = find(QStringLiteral("ticket_number"))->property("color").value<QColor>();
            m_model->ok();
            settle();
            return c;
        };
        QCOMPARE(number_color(live_with_theme(QStringLiteral("default"))), QColor("#F2A900"));
        QCOMPARE(number_color(live_with_theme(QStringLiteral("bna-dark"))), QColor("#8BD45E"));
        // A dark accent on a dark page: the text colour instead.
        QCOMPARE(number_color(live_with_theme(QStringLiteral("default"), {{QStringLiteral("theme.accent"), QStringLiteral("#0B3D91")}})),
                 QColor("#FFFFFF"));
    }

    void a_service_shows_its_colour_on_the_edge()
    {
        settle();
        QCOMPARE(find(QStringLiteral("service_A"))->property("edge_color").value<QColor>(), QColor("#0B3D91"));
        // No colour of its own: the bank's accent.
        QCOMPARE(find(QStringLiteral("service_C"))->property("edge_color").value<QColor>(),
                 QColor(m_model->theme().value(QStringLiteral("accent")).toString()));
    }

    void a_new_page_fades_in()
    {
        settle();
        m_model->choose_service(3);
        QQuickItem *loader = find(QStringLiteral("page_loader"));
        QVERIFY(loader->opacity() < 1);
        QTRY_COMPARE(loader->opacity(), 1.0);
    }

    void the_idle_screen_data()
    {
        QTest::addColumn<QString>("mode");
        QTest::addColumn<QString>("lang");
        QTest::newRow("logo fr") << QStringLiteral("logo") << QStringLiteral("fr");
        QTest::newRow("logo ar") << QStringLiteral("logo") << QStringLiteral("ar");
        QTest::newRow("background") << QStringLiteral("background") << QStringLiteral("fr");
    }

    void the_idle_screen()
    {
        QFETCH(QString, mode);
        QFETCH(QString, lang);
        QJsonObject live = live_with(QStringLiteral("kiosk.idle_screen"), mode);
        QJsonObject settings = live.value(QLatin1String("settings")).toObject();
        settings.insert(QStringLiteral("kiosk.default_language"), lang);
        live.insert(QStringLiteral("settings"), settings);
        m_model->apply(live, status_fixture(true), true);
        m_model->set_durations({60000, 60000, 60000, 60000, 50});
        m_model->touched();
        QTRY_COMPARE(m_model->page(), QStringLiteral("idle"));
        settle();
        QVERIFY(find(QStringLiteral("idle_page")));
        QCOMPARE(find(QStringLiteral("idle_welcome"))->property("text").toString(), m_model->welcome_text());
        QVERIFY(find(QStringLiteral("lang_ar")));

        // A tap on a language button wakes it in that language.
        QQuickItem *fr = find(QStringLiteral("lang_en"));
        QTest::mouseClick(m_view, Qt::LeftButton, {}, fr->mapToScene(QPointF(fr->width() / 2, fr->height() / 2)).toPoint());
        QTRY_COMPARE(m_model->page(), QStringLiteral("start"));
        QCOMPARE(m_model->lang(), QStringLiteral("en"));
    }

    void a_tap_on_the_idle_screen_shows_the_services()
    {
        m_model->set_durations({60000, 60000, 60000, 60000, 50});
        m_model->touched();
        QTRY_COMPARE(m_model->page(), QStringLiteral("idle"));
        settle();
        QTest::mouseClick(m_view, Qt::LeftButton, {}, QPoint(20, m_view->height() - 20));
        QTRY_COMPARE(m_model->page(), QStringLiteral("start"));
    }

    void each_template_data()
    {
        QTest::addColumn<QString>("tpl");
        QTest::newRow("grid") << QStringLiteral("grid");
        QTest::newRow("list") << QStringLiteral("list");
        QTest::newRow("largeButtons") << QStringLiteral("largeButtons");
        QTest::newRow("unknown") << QStringLiteral("carousel");
    }

    void each_template()
    {
        QFETCH(QString, tpl);
        m_model->apply(live_with(QStringLiteral("kiosk.template"), tpl), status_fixture(true), true);
        settle();
        QQuickItem *a = find(QStringLiteral("service_A"));
        QQuickItem *c = find(QStringLiteral("service_C"));
        QVERIFY(a && c);
        QVERIFY(a->height() >= 96);
        // Grid: side by side. List and large buttons: one above the other.
        if (tpl == QLatin1String("list") || tpl == QLatin1String("largeButtons"))
            QVERIFY(c->y() > a->y());
        else
            QCOMPARE(c->y(), a->y());
    }

    void many_services_scroll_instead_of_shrinking()
    {
        QJsonObject live = live_with(QStringLiteral("kiosk.template"), QStringLiteral("largeButtons"));
        QJsonArray services;
        for (int i = 0; i < 12; ++i)
            services << QJsonObject{{QStringLiteral("id"), 100 + i}, {QStringLiteral("code"), QStringLiteral("S%1").arg(i)},
                                    {QStringLiteral("name"), QJsonObject{{QStringLiteral("fr"), QStringLiteral("Service %1").arg(i)}}},
                                    {QStringLiteral("active"), true}, {QStringLiteral("sort_order"), i}};
        live.insert(QStringLiteral("services"), services);
        m_model->apply(live, status_fixture(true), true);
        settle();
        QQuickItem *last = find(QStringLiteral("service_S11"));
        QVERIFY(last);
        QVERIFY(last->height() >= 96);
    }
};

QTEST_MAIN(tst_qml_pages)
#include "tst_qml_pages.moc"
