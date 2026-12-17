#include <QJsonArray>
#include <QSignalSpy>
#include <QTest>

#include "fixtures.h"
#include "kiosk_model.h"

// The kiosk screen's logic (specs/003-kiosk/data-model.md, "Screen model"),
// with a fake server and printer and short page durations.
class tst_kiosk_model : public QObject
{
    Q_OBJECT

    struct fake_t {
        int issued = 0;
        int last_service = -1;
        int last_category = -1;
        QString last_lang;
        bool answer_now = true;
        kiosk_model::issue_answer answer{true, ticket_fixture(), {}};
        std::function<void(const kiosk_model::issue_answer &)> pending;
        bool print_ok = true;
        int printed = 0;
    };

    // A model on the kiosk fixture, wired to f.
    static void wire(kiosk_model &m, fake_t &f, const QJsonObject &live = kiosk_live_fixture(),
                     const QJsonObject &status = status_fixture(true), bool online = true)
    {
        m.set_durations({200, 400, 150, 300, 5000});
        m.set_issue_fn([&f](int service, int category, const QString &lang,
                            std::function<void(const kiosk_model::issue_answer &)> done) {
            ++f.issued;
            f.last_service = service;
            f.last_category = category;
            f.last_lang = lang;
            if (f.answer_now)
                done(f.answer);
            else
                f.pending = done;
        });
        m.set_print_fn([&f](const QJsonObject &, std::function<void(bool)> done) {
            ++f.printed;
            done(f.print_ok);
        });
        m.apply(live, status, online);
    }

    static QJsonObject without_categories()
    {
        QJsonObject live = kiosk_live_fixture();
        live.insert(QStringLiteral("priority_categories"), QJsonArray());
        return live;
    }

    static QStringList service_names(const kiosk_model &m)
    {
        QStringList out;
        for (const QVariant &v : m.services())
            out << v.toMap().value(QStringLiteral("name")).toString();
        return out;
    }

private slots:
    void active_services_in_the_admins_order()
    {
        kiosk_model m;
        fake_t f;
        wire(m, f);
        QCOMPARE(service_names(m), (QStringList{QStringLiteral("Caisse"), QStringLiteral("Conseil")}));
        const QVariantMap first = m.services().first().toMap();
        QCOMPARE(first.value(QStringLiteral("color")).toString(), QStringLiteral("#0B3D91"));
        QCOMPARE(m.services().at(1).toMap().value(QStringLiteral("color")).toString(), QString()); // theme colour
    }

    void meta_follows_the_kiosk_settings()
    {
        kiosk_model m;
        fake_t f;
        wire(m, f);
        QCOMPARE(m.services().first().toMap().value(QStringLiteral("meta")).toString(),
                 QStringLiteral("4 en attente  ·  ~10 min"));
        // No estimate for a service without one.
        QCOMPARE(m.services().at(1).toMap().value(QStringLiteral("meta")).toString(), QStringLiteral("0 en attente"));

        QJsonObject live = kiosk_live_fixture();
        QJsonObject settings = live.value(QLatin1String("settings")).toObject();
        settings.insert(QStringLiteral("kiosk.show_waiting_count"), false);
        settings.insert(QStringLiteral("kiosk.show_estimated_wait"), false);
        live.insert(QStringLiteral("settings"), settings);
        m.apply(live, status_fixture(true), true);
        QCOMPARE(m.services().first().toMap().value(QStringLiteral("meta")).toString(), QString());
    }

    void a_tap_without_categories_issues_a_normal_ticket()
    {
        kiosk_model m;
        fake_t f;
        wire(m, f, without_categories());
        QCOMPARE(m.page(), QStringLiteral("start"));
        m.choose_service(3);
        QCOMPARE(f.issued, 1);
        QCOMPARE(f.last_service, 3);
        QCOMPARE(f.last_category, 0);
        QCOMPARE(f.last_lang, QStringLiteral("fr"));
        QCOMPARE(m.page(), QStringLiteral("result"));
        QCOMPARE(m.ticket_number(), QStringLiteral("A007"));
        QCOMPARE(m.ticket_service(), QStringLiteral("Caisse"));
        QCOMPARE(m.ticket_meta(), QStringLiteral("4 en attente  ·  ~21 min")); // position 5: 4 ahead
        QCOMPARE(m.print_state(), QStringLiteral("printed"));
        QCOMPARE(f.printed, 1);
    }

    void priority_mode_none_skips_the_saved_categories()
    {
        QJsonObject live = kiosk_live_fixture();
        QJsonObject settings = live.value(QLatin1String("settings")).toObject();
        settings.insert(QStringLiteral("priority.mode"), QStringLiteral("none"));
        live.insert(QStringLiteral("settings"), settings);
        kiosk_model m;
        fake_t f;
        wire(m, f, live);
        QVERIFY(m.categories().isEmpty());
        m.choose_service(3);
        QCOMPARE(f.issued, 1);
        QCOMPARE(f.last_category, 0);
        QCOMPARE(m.page(), QStringLiteral("result"));
        QCOMPARE(f.printed, 1);
    }

    void categories_come_after_the_service_normal_first()
    {
        kiosk_model m;
        fake_t f;
        wire(m, f);
        m.choose_service(3);
        QCOMPARE(m.page(), QStringLiteral("category"));
        QCOMPARE(f.issued, 0);
        QCOMPARE(m.chosen_service_name(), QStringLiteral("Caisse"));
        const QVariantList cats = m.categories();
        QCOMPARE(cats.size(), 3);
        QCOMPARE(cats.first().toMap().value(QStringLiteral("id")).toInt(), 0);
        QCOMPARE(cats.at(1).toMap().value(QStringLiteral("name")).toString(), QStringLiteral("Personnes âgées"));

        m.choose_category(2);
        QCOMPARE(f.last_category, 2);
        QCOMPARE(m.page(), QStringLiteral("result"));
    }

    void back_from_the_categories()
    {
        kiosk_model m;
        fake_t f;
        wire(m, f);
        m.choose_service(3);
        m.back();
        QCOMPARE(m.page(), QStringLiteral("start"));
        QCOMPARE(f.issued, 0);
    }

    void a_printed_ticket_stays_8_s_or_until_ok()
    {
        kiosk_model m;
        fake_t f;
        wire(m, f, without_categories());
        m.choose_service(3);
        QCOMPARE(m.page(), QStringLiteral("result"));
        QTest::qWait(120);
        QCOMPARE(m.page(), QStringLiteral("result"));
        QTRY_COMPARE_WITH_TIMEOUT(m.page(), QStringLiteral("start"), 1000); // result_ms = 200

        m.choose_service(3);
        m.ok();
        QCOMPARE(m.page(), QStringLiteral("start"));
    }

    void a_failed_print_stays_longer()
    {
        kiosk_model m;
        fake_t f;
        f.print_ok = false;
        wire(m, f, without_categories());
        m.choose_service(3);
        QCOMPARE(m.print_state(), QStringLiteral("failed"));
        QTest::qWait(280); // past result_ms (200), before result_unprinted_ms (400)
        QCOMPARE(m.page(), QStringLiteral("result"));
        QTRY_COMPARE_WITH_TIMEOUT(m.page(), QStringLiteral("start"), 1000);
    }

    void one_ticket_per_tap()
    {
        kiosk_model m;
        fake_t f;
        f.answer_now = false;
        wire(m, f, without_categories());
        m.choose_service(3);
        QCOMPARE(m.page(), QStringLiteral("working"));
        m.choose_service(3);
        m.choose_service(5);
        QCOMPARE(f.issued, 1);
        f.pending(f.answer);
        QCOMPARE(m.page(), QStringLiteral("result"));
    }

    void a_late_answer_is_dropped()
    {
        kiosk_model m;
        fake_t f;
        f.answer_now = false;
        wire(m, f, without_categories());
        m.choose_service(3);
        QTRY_COMPARE_WITH_TIMEOUT(m.page(), QStringLiteral("message"), 1000); // request_ms = 300
        QCOMPARE(m.message_text(), QStringLiteral("Service momentanément indisponible"));
        f.pending(f.answer);
        QCOMPARE(m.page(), QStringLiteral("message"));
        QCOMPARE(f.printed, 0);
    }

    void refusals_show_their_text()
    {
        const QList<std::pair<QString, QString>> cases{
            {QStringLiteral("branch_closed"), QStringLiteral("kiosk.branch_closed")},
            {QStringLiteral("daily_limit_reached"), QStringLiteral("kiosk.daily_limit_reached")},
            {QStringLiteral("service_inactive"), QStringLiteral("kiosk.service_unavailable")},
            {QStringLiteral("offline"), QStringLiteral("kiosk.offline")},
            {QStringLiteral("validation_failed"), QStringLiteral("kiosk.service_unavailable")},
        };
        for (const auto &[code, key] : cases) {
            kiosk_model m;
            fake_t f;
            f.answer = {false, {}, code};
            wire(m, f, without_categories());
            m.choose_service(3);
            QCOMPARE(m.page(), QStringLiteral("message"));
            QCOMPARE(m.message_text(), m.t(key));
            QTRY_COMPARE_WITH_TIMEOUT(m.page(), QStringLiteral("start"), 1000);
        }
    }

    void the_closed_branch_offers_no_service()
    {
        kiosk_model m;
        fake_t f;
        wire(m, f, kiosk_live_fixture(), status_fixture(false));
        QCOMPARE(m.page(), QStringLiteral("closed"));
        m.choose_service(3);
        QCOMPARE(f.issued, 0);
        m.apply(kiosk_live_fixture(), status_fixture(true), true);
        QCOMPARE(m.page(), QStringLiteral("start"));
    }

    void the_next_opening_follows_the_server_clock()
    {
        kiosk_model m;
        fake_t f;
        QJsonObject live = kiosk_live_fixture();
        QJsonObject settings = live.value(QLatin1String("settings")).toObject();
        // server_time is Wednesday 2026-12-09 09:00 +01:00; the branch opens at 13:00 that day.
        settings.insert(QStringLiteral("hours.weekly"),
                        QJsonDocument::fromJson(R"({"3": [{"from": "13:00", "to": "16:00"}]})").object());
        live.insert(QStringLiteral("settings"), settings);
        wire(m, f, live, status_fixture(false));
        QVERIFY2(m.opens_at_text().contains(QStringLiteral("13:00")), qPrintable(m.opens_at_text()));
    }

    void the_language_resets_for_the_next_customer()
    {
        kiosk_model m;
        fake_t f;
        wire(m, f, without_categories());
        QSignalSpy lang(&m, &kiosk_model::langChanged);
        m.choose_language(QStringLiteral("ar"));
        QCOMPARE(m.lang(), QStringLiteral("ar"));
        QVERIFY(m.rtl());
        QCOMPARE(service_names(m).first(), QStringLiteral("الصندوق"));
        m.choose_service(3);
        QCOMPARE(f.last_lang, QStringLiteral("ar"));
        m.ok();
        QCOMPARE(m.lang(), QStringLiteral("fr"));
        QVERIFY(!m.rtl());
        QCOMPARE(lang.count(), 2);
    }

    static QJsonObject with_languages(const QJsonArray &langs, const QString &default_lang)
    {
        QJsonObject live = kiosk_live_fixture();
        QJsonObject settings = live.value(QLatin1String("settings")).toObject();
        settings.insert(QStringLiteral("kiosk.languages"), langs);
        settings.insert(QStringLiteral("kiosk.default_language"), default_lang);
        live.insert(QStringLiteral("settings"), settings);
        return live;
    }

    void languages_in_the_banks_order_with_their_own_names()
    {
        kiosk_model m;
        fake_t f;
        wire(m, f);
        QStringList codes, labels;
        for (const QVariant &v : m.languages()) {
            codes << v.toMap().value(QStringLiteral("code")).toString();
            labels << v.toMap().value(QStringLiteral("label")).toString();
        }
        QCOMPARE(codes, (QStringList{QStringLiteral("fr"), QStringLiteral("ar"), QStringLiteral("en")}));
        QCOMPARE(labels, (QStringList{QStringLiteral("Français"), QStringLiteral("العربية"), QStringLiteral("English")}));
    }

    void one_language_shows_no_choice()
    {
        kiosk_model m;
        fake_t f;
        wire(m, f, with_languages({QStringLiteral("ar")}, QStringLiteral("ar")));
        QVERIFY(m.languages().isEmpty());
        QCOMPARE(m.lang(), QStringLiteral("ar"));
        QVERIFY(m.rtl());
    }

    void a_default_language_not_offered_takes_the_first_offered()
    {
        kiosk_model m;
        fake_t f;
        wire(m, f, with_languages({QStringLiteral("ar"), QStringLiteral("en")}, QStringLiteral("fr")));
        QCOMPARE(m.default_lang(), QStringLiteral("ar"));
        QCOMPARE(m.lang(), QStringLiteral("ar"));
        // A language the kiosk does not offer cannot be chosen.
        m.choose_language(QStringLiteral("fr"));
        QCOMPARE(m.lang(), QStringLiteral("ar"));
    }

    void everything_shown_follows_the_language()
    {
        kiosk_model m;
        fake_t f;
        wire(m, f);
        m.choose_language(QStringLiteral("en"));
        QCOMPARE(m.welcome_text(), QStringLiteral("Welcome"));
        QCOMPARE(m.brand_name(), QStringLiteral("Test Bank"));
        QCOMPARE(service_names(m), (QStringList{QStringLiteral("Cash desk"), QStringLiteral("Advice")}));
        QCOMPARE(m.services().first().toMap().value(QStringLiteral("meta")).toString(), QStringLiteral("4 waiting  ·  ~10 min"));
        m.choose_service(3);
        QCOMPARE(m.chosen_service_name(), QStringLiteral("Cash desk"));
        QCOMPARE(m.categories().at(0).toMap().value(QStringLiteral("name")).toString(), QStringLiteral("Please take your ticket"));
        QCOMPARE(m.categories().at(2).toMap().value(QStringLiteral("name")).toString(), QStringLiteral("Pregnant women"));
    }

    void a_name_missing_in_the_language_falls_back_to_the_default_language()
    {
        kiosk_model m;
        fake_t f;
        QJsonObject live = kiosk_live_fixture();
        QJsonArray services = live.value(QLatin1String("services")).toArray();
        QJsonObject s = services.at(1).toObject();
        s.insert(QStringLiteral("name"), QJsonObject{{QStringLiteral("fr"), QStringLiteral("Caisse")}});
        services.replace(1, s);
        live.insert(QStringLiteral("services"), services);
        wire(m, f, live);
        m.choose_language(QStringLiteral("ar"));
        QCOMPARE(service_names(m).first(), QStringLiteral("Caisse"));
        // A text the bank has not translated: the contract's Arabic, never the key.
        QVERIFY(!m.tx().value(QStringLiteral("kiosk.choose_service")).toString().startsWith(QStringLiteral("kiosk.")));
    }

    void the_language_resets_after_a_message_and_after_idle()
    {
        kiosk_model m;
        fake_t f;
        f.answer = {false, {}, QStringLiteral("daily_limit_reached")};
        wire(m, f, without_categories());
        m.choose_language(QStringLiteral("ar"));
        m.choose_service(3);
        QCOMPARE(m.page(), QStringLiteral("message"));
        QCOMPARE(m.message_text(), QStringLiteral("لا مزيد من التذاكر لهذه الخدمة اليوم"));
        QTRY_COMPARE_WITH_TIMEOUT(m.lang(), QStringLiteral("fr"), 1000);

        m.set_durations({200, 400, 150, 300, 150});
        m.choose_language(QStringLiteral("en"));
        QCOMPARE(m.lang(), QStringLiteral("en"));
        QTRY_COMPARE_WITH_TIMEOUT(m.lang(), QStringLiteral("fr"), 1000);
    }

    void the_language_cannot_change_mid_ticket()
    {
        kiosk_model m;
        fake_t f;
        f.answer_now = false;
        wire(m, f, without_categories());
        m.choose_service(3);
        m.choose_language(QStringLiteral("ar"));
        QCOMPARE(m.lang(), QStringLiteral("fr"));
    }

    void an_unknown_template_is_the_grid()
    {
        kiosk_model m;
        fake_t f;
        QJsonObject live = kiosk_live_fixture();
        QJsonObject settings = live.value(QLatin1String("settings")).toObject();
        settings.insert(QStringLiteral("kiosk.template"), QStringLiteral("largeButtons"));
        live.insert(QStringLiteral("settings"), settings);
        wire(m, f, live);
        QCOMPARE(m.template_name(), QStringLiteral("largeButtons"));
        settings.insert(QStringLiteral("kiosk.template"), QStringLiteral("carousel"));
        live.insert(QStringLiteral("settings"), settings);
        m.apply(live, status_fixture(true), true);
        QCOMPARE(m.template_name(), QStringLiteral("grid"));
    }

    void the_theme_takes_the_banks_colours_or_the_contracts()
    {
        kiosk_model m;
        fake_t f;
        QJsonObject live = kiosk_live_fixture();
        QJsonObject settings = live.value(QLatin1String("settings")).toObject();
        settings.insert(QStringLiteral("theme.accent"), QStringLiteral("not a colour"));
        live.insert(QStringLiteral("settings"), settings);
        wire(m, f, live);
        const QVariantMap theme = m.theme();
        QCOMPARE(theme.value(QStringLiteral("primary")).toString(), QStringLiteral("#112233")); // the bank's
        QCOMPARE(theme.value(QStringLiteral("accent")).toString(), QStringLiteral("#F2A900"));  // invalid: default
        QCOMPARE(theme.value(QStringLiteral("background")).toString(), QStringLiteral("#061E48")); // unset: default
        QCOMPARE(theme.size(), 17); // 13 colours, gradient, gradient_angle, glass, is_light
    }

    // 004 US3: the gradient, glass and text-on-danger settings (data-model.md §2).
    void the_theme_has_the_gradient_and_glass()
    {
        kiosk_model m;
        fake_t f;
        wire(m, f, live_with_theme(QStringLiteral("bna-dark"), {{QStringLiteral("theme.glass"), false}}));
        const QVariantMap dark = m.theme();
        QCOMPARE(dark.value(QStringLiteral("primary_end")).toString(), QStringLiteral("#2A5E10"));
        QCOMPARE(dark.value(QStringLiteral("background_end")).toString(), QStringLiteral("#0D3B1C"));
        QCOMPARE(dark.value(QStringLiteral("text_on_danger")).toString(), QStringLiteral("#1A0505"));
        QCOMPARE(dark.value(QStringLiteral("gradient")).toString(), QStringLiteral("linear"));
        QCOMPARE(dark.value(QStringLiteral("gradient_angle")).toInt(), 135);
        QCOMPARE(dark.value(QStringLiteral("glass")), QVariant(false));
        QCOMPARE(dark.value(QStringLiteral("is_light")), QVariant(false));

        m.apply(live_with_theme(QStringLiteral("bna-light")), status_fixture(true), true);
        QCOMPARE(m.theme().value(QStringLiteral("is_light")), QVariant(true));
    }

    void bad_look_values_fall_back_to_the_contract_data()
    {
        QTest::addColumn<QString>("key");
        QTest::addColumn<QJsonValue>("value");
        QTest::addColumn<QVariant>("shown");
        const auto row = [](const char *name, const char *key, const QJsonValue &value, const QVariant &shown) {
            QTest::newRow(name) << QString::fromLatin1(key) << value << shown;
        };
        const QString none = QStringLiteral("none");
        row("unknown gradient", "gradient", QStringLiteral("conic"), none);
        row("null gradient", "gradient", QJsonValue::Null, none);
        row("angle too large", "gradient_angle", 360, 135);
        row("negative angle", "gradient_angle", -1, 135);
        row("angle with a fraction", "gradient_angle", 12.5, 135);
        row("angle as a word", "gradient_angle", QStringLiteral("up"), 135);
        row("angle 0 is valid", "gradient_angle", 0, 0);
        row("background_end", "background_end", QStringLiteral("blue"), QStringLiteral("#061E48")); // #RRGGBB only
        row("primary_end", "primary_end", QStringLiteral("#12"), QStringLiteral("#0B3D91"));
        row("text_on_danger", "text_on_danger", 7, QStringLiteral("#FFFFFF"));
        row("glass", "glass", QStringLiteral("maybe"), true);
    }

    void bad_look_values_fall_back_to_the_contract()
    {
        QFETCH(QString, key);
        QFETCH(QJsonValue, value);
        QFETCH(QVariant, shown);
        kiosk_model m;
        fake_t f;
        wire(m, f, live_with_theme(QStringLiteral("default"), {{QStringLiteral("theme.") + key, value}}));
        QCOMPARE(m.theme().value(key), shown);
    }

    void the_assets_the_screen_and_the_ticket_need()
    {
        kiosk_model m;
        fake_t f;
        QJsonObject live = kiosk_live_fixture();
        QJsonObject settings = live.value(QLatin1String("settings")).toObject();
        settings.insert(QStringLiteral("brand.background"), 11);
        settings.insert(QStringLiteral("brand.font_arabic"), 12);
        settings.insert(QStringLiteral("ticket.logo"), 13);
        live.insert(QStringLiteral("settings"), settings);
        wire(m, f, live);
        QList<int> ids = m.wanted_assets();
        std::sort(ids.begin(), ids.end());
        QCOMPARE(ids, (QList<int>{7, 9, 11, 12, 13})); // logo, service icon, background, font, ticket logo
    }

    void images_show_once_they_are_on_disk()
    {
        kiosk_model m;
        fake_t f;
        QSet<int> on_disk;
        m.set_asset_path_fn([&on_disk](int id) { return on_disk.contains(id) ? QStringLiteral("/cache/%1").arg(id) : QString(); });
        wire(m, f);
        QCOMPARE(m.logo_url(), QString());
        QCOMPARE(m.services().first().toMap().value(QStringLiteral("icon_url")).toString(), QString());

        QSignalSpy changed(&m, &kiosk_model::contentChanged);
        on_disk = {7, 9};
        m.assets_changed();
        QCOMPARE(changed.count(), 1);
        QCOMPARE(m.logo_url(), QStringLiteral("file:///cache/7"));
        QCOMPARE(m.services().first().toMap().value(QStringLiteral("icon_url")).toString(), QStringLiteral("file:///cache/9"));
        QCOMPARE(m.background_url(), QString());
    }

    void the_mono_logo_stands_in_for_the_logo()
    {
        kiosk_model m;
        fake_t f;
        m.set_asset_path_fn([](int id) { return id == 8 ? QStringLiteral("/cache/8") : QString(); });
        QJsonObject live = kiosk_live_fixture();
        QJsonObject settings = live.value(QLatin1String("settings")).toObject();
        settings.insert(QStringLiteral("brand.logo"), QJsonValue::Null);
        settings.insert(QStringLiteral("brand.logo_mono"), 8);
        live.insert(QStringLiteral("settings"), settings);
        wire(m, f, live);
        QCOMPARE(m.logo_url(), QStringLiteral("file:///cache/8"));
    }

    void the_font_follows_the_script()
    {
        kiosk_model m;
        fake_t f;
        wire(m, f);
        QCOMPARE(m.font_family(), QString()); // no bank font: the system's
        m.set_fonts(QStringLiteral("Bank Sans"), QStringLiteral("Bank Arabic"));
        QCOMPARE(m.font_family(), QStringLiteral("Bank Sans"));
        m.choose_language(QStringLiteral("ar"));
        QCOMPARE(m.font_family(), QStringLiteral("Bank Arabic"));
        m.set_fonts(QStringLiteral("Bank Sans"), QString());
        QCOMPARE(m.font_family(), QStringLiteral("Bank Sans")); // no Arabic font: the Latin one, Qt falls back per glyph
    }

    static QJsonObject with_idle(const QJsonValue &mode)
    {
        QJsonObject live = without_categories();
        QJsonObject settings = live.value(QLatin1String("settings")).toObject();
        settings.insert(QStringLiteral("kiosk.idle_screen"), mode);
        live.insert(QStringLiteral("settings"), settings);
        return live;
    }

    static void short_idle(kiosk_model &m) { m.set_durations({200, 400, 150, 300, 150}); }

    void idle_shows_the_banks_welcome_screen_data()
    {
        QTest::addColumn<QJsonValue>("mode");
        QTest::addColumn<QString>("expected");
        QTest::newRow("logo") << QJsonValue(QStringLiteral("logo")) << QStringLiteral("logo");
        QTest::newRow("background") << QJsonValue(QStringLiteral("background")) << QStringLiteral("background");
        QTest::newRow("unknown") << QJsonValue(QStringLiteral("video")) << QStringLiteral("logo");
    }

    void idle_shows_the_banks_welcome_screen()
    {
        QFETCH(QJsonValue, mode);
        QFETCH(QString, expected);
        kiosk_model m;
        fake_t f;
        wire(m, f, with_idle(mode));
        short_idle(m);
        m.touched();
        QCOMPARE(m.idle_mode(), expected);
        m.choose_language(QStringLiteral("ar"));
        QTRY_COMPARE_WITH_TIMEOUT(m.page(), QStringLiteral("idle"), 1000);
        QCOMPARE(m.lang(), QStringLiteral("fr")); // the default language for the next customer
        // It stays idle (no flicker back to start) until someone touches it.
        QTest::qWait(400);
        QCOMPARE(m.page(), QStringLiteral("idle"));
    }

    void the_services_idle_mode_stays_on_the_start_page()
    {
        kiosk_model m;
        fake_t f;
        wire(m, f, with_idle(QStringLiteral("services")));
        short_idle(m);
        m.touched();
        m.choose_language(QStringLiteral("ar"));
        QTRY_COMPARE_WITH_TIMEOUT(m.lang(), QStringLiteral("fr"), 1000);
        QCOMPARE(m.page(), QStringLiteral("start"));
    }

    void a_touch_wakes_it_without_a_ticket()
    {
        kiosk_model m;
        fake_t f;
        wire(m, f, with_idle(QStringLiteral("logo")));
        short_idle(m);
        m.touched();
        QTRY_COMPARE_WITH_TIMEOUT(m.page(), QStringLiteral("idle"), 1000);
        m.choose_service(3); // a tap where a button was: nothing
        QCOMPARE(f.issued, 0);
        QCOMPARE(m.page(), QStringLiteral("idle"));
        m.wake();
        QCOMPARE(m.page(), QStringLiteral("start"));
        QCOMPARE(f.issued, 0);
    }

    void a_language_on_the_idle_screen_wakes_it_in_that_language()
    {
        kiosk_model m;
        fake_t f;
        wire(m, f, with_idle(QStringLiteral("logo")));
        short_idle(m);
        m.touched();
        QTRY_COMPARE_WITH_TIMEOUT(m.page(), QStringLiteral("idle"), 1000);
        m.choose_language(QStringLiteral("ar"));
        QCOMPARE(m.page(), QStringLiteral("start"));
        QCOMPARE(m.lang(), QStringLiteral("ar"));
    }

    void idle_waits_while_a_ticket_is_under_way()
    {
        kiosk_model m;
        fake_t f;
        f.answer_now = false;
        wire(m, f, with_idle(QStringLiteral("logo")));
        m.set_durations({200, 400, 150, 5000, 100});
        m.choose_service(3);
        QTest::qWait(300);
        QCOMPARE(m.page(), QStringLiteral("working"));
        f.pending(f.answer);
        QCOMPARE(m.page(), QStringLiteral("result"));
    }

    void the_closed_branch_also_rests_and_wakes_closed()
    {
        kiosk_model m;
        fake_t f;
        wire(m, f, with_idle(QStringLiteral("logo")), status_fixture(false));
        short_idle(m);
        m.touched();
        QTRY_COMPARE_WITH_TIMEOUT(m.page(), QStringLiteral("idle"), 1000);
        m.wake();
        QCOMPARE(m.page(), QStringLiteral("closed"));
    }

    void no_active_service_offers_nothing()
    {
        kiosk_model m;
        fake_t f;
        QJsonObject live = without_categories();
        live.insert(QStringLiteral("services"), QJsonArray());
        wire(m, f, live);
        QVERIFY(m.services().isEmpty());
        m.choose_service(3);
        QCOMPARE(f.issued, 0);
        QCOMPARE(m.message_text(), m.t(QStringLiteral("kiosk.service_unavailable")));
    }

    void texts_for_qml_are_in_the_current_language()
    {
        kiosk_model m;
        fake_t f;
        wire(m, f);
        QCOMPARE(m.tx().value(QStringLiteral("kiosk.choose_service")).toString(), QStringLiteral("Choisissez un service"));
        QCOMPARE(m.tx().value(QStringLiteral("kiosk.ok")).toString(), QStringLiteral("OK"));
        m.choose_language(QStringLiteral("ar"));
        QCOMPARE(m.tx().value(QStringLiteral("kiosk.ok")).toString(), QStringLiteral("حسناً"));
    }

    void offline_taps_issue_nothing()
    {
        kiosk_model m;
        fake_t f;
        wire(m, f, without_categories(), status_fixture(true), false);
        QVERIFY(!m.online());
        m.choose_service(3);
        QCOMPARE(f.issued, 0);
        QCOMPARE(m.page(), QStringLiteral("message"));
        QCOMPARE(m.message_text(), m.t(QStringLiteral("kiosk.offline")));
    }
};

QTEST_GUILESS_MAIN(tst_kiosk_model)
#include "tst_kiosk_model.moc"
