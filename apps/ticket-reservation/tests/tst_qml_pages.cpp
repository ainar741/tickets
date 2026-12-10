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

Q_IMPORT_QML_PLUGIN(BankQueue_KioskPlugin)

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
        m_model = new kiosk_model;
        m_model->set_durations({60000, 60000, 60000, 60000, 60000});
        m_model->set_issue_fn([](int, int, const QString &, std::function<void(const kiosk_model::issue_answer &)> done) {
            done({true, ticket_fixture(), {}});
        });
        m_model->set_print_fn([this](const QJsonObject &, std::function<void(bool)> done) { done(m_print_ok); });
        m_model->apply(kiosk_live_fixture(), status_fixture(true), true);
        m_view = new QQuickView;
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
