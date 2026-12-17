#include "kiosk_view.h"

#include <QFontDatabase>
#include <QGuiApplication>
#include <QImage>
#include <QJsonArray>
#include <QQmlContext>
#include <QQmlEngine>
#include <QScreen>
#include <QTimer>
#include <QtQml/QQmlExtensionPlugin>

#include "api_client.h"
#include "asset_store.h"
#include "kiosk_model.h"
#include "look_fonts.h"
#include "texts.h"
#include "ticket_printer.h"

Q_IMPORT_QML_PLUGIN(BankQueue_KioskPlugin)
Q_IMPORT_QML_PLUGIN(BankQueue_LookPlugin)

kiosk_view::kiosk_view(const kiosk_config &config, QWindow *parent)
    : QQuickView(parent)
    , m_config(config)
    , m_api(new api_client(config.server, config.branch_id, this))
    , m_model(new kiosk_model(this))
{
    setResizeMode(QQuickView::SizeRootObjectToView);
    setTitle(QStringLiteral("ticket-reservation"));
    setCursor(Qt::BlankCursor); // touch only

    m_model->set_issue_fn([this](int service_id, int category_id, const QString &lang,
                                 std::function<void(const kiosk_model::issue_answer &)> done) {
        m_api->issue_ticket(service_id, category_id, lang, [done](const api_client::issue_result &r) {
            done({r.ok, r.ticket, r.error_code});
        });
    });
    m_model->set_print_fn([this](const QJsonObject &ticket, std::function<void(bool)> done) { print(ticket, done); });

    m_model->set_asset_path_fn([this](int id) { return m_api->assets()->path_for(id); });
    connect(m_api->assets(), &asset_store::ready, this, [this] {
        load_fonts();
        m_model->assets_changed();
    });

    auto apply = [this] {
        m_model->apply(m_api->live(), m_api->status(), m_api->online());
        m_api->assets()->want(m_api->live(), m_model->wanted_assets());
        load_fonts();
        // BQ_KIOSK_LANG: the customer's language, once the offered languages are known.
        if (!m_lang_set && !m_api->live().isEmpty() && qEnvironmentVariableIsSet("BQ_KIOSK_LANG")) {
            m_lang_set = true;
            m_model->choose_language(qEnvironmentVariable("BQ_KIOSK_LANG"));
        }
        autotest_step();
    };
    connect(m_api, &api_client::live_changed, this, apply);
    connect(m_api, &api_client::status_changed, this, apply);
    connect(m_api, &api_client::online_changed, this, apply);
    connect(m_api, &api_client::online_changed, this, [](bool online) {
        qInfo("kiosk: %s", online ? "online" : "offline (showing the last known state)");
    });
    connect(m_model, &kiosk_model::pageChanged, this, &kiosk_view::autotest_step);
    connect(m_model, &kiosk_model::ticketChanged, this, &kiosk_view::autotest_step);

    rootContext()->setContextProperty(QStringLiteral("kiosk"), m_model);
    loadFromModule("BankQueue.Kiosk", "Main");
    if (status() == QQuickView::Error)
        for (const QQmlError &e : errors())
            qWarning("kiosk: %s", qPrintable(e.toString()));

    // Follow the primary screen if it changes (e.g. main monitor replugged).
    connect(qGuiApp, &QGuiApplication::primaryScreenChanged, this, &kiosk_view::place_on_primary_screen);
}

void kiosk_view::start()
{
    place_on_primary_screen();
    m_model->apply(m_api->live(), m_api->status(), m_api->online());
    m_api->start();
}

void kiosk_view::load_fonts()
{
    // A font file is loaded once; its family is what QML asks for.
    auto family = [this](int asset_id) -> QString {
        const QString path = m_api->assets()->path_for(asset_id);
        if (path.isEmpty())
            return {};
        if (!m_font_families.contains(path)) {
            const int id = QFontDatabase::addApplicationFont(path);
            const QStringList families = QFontDatabase::applicationFontFamilies(id);
            if (families.isEmpty())
                qWarning("kiosk: %s is not a font", qPrintable(path));
            m_font_families.insert(path, families.value(0));
        }
        return m_font_families.value(path);
    };
    // Without a bank font, the bundled IBM Plex. Arabic never takes the bank's
    // Latin font, which may have no Arabic letters.
    const look_fonts::families_t defaults = look_fonts::load_defaults();
    QString latin = family(m_model->font_asset(QStringLiteral("latin")));
    if (latin.isEmpty())
        latin = defaults.latin;
    QString arabic = family(m_model->font_asset(QStringLiteral("arabic")));
    if (arabic.isEmpty())
        arabic = defaults.arabic;
    m_model->set_fonts(latin, arabic);
}

bool kiosk_view::event(QEvent *event)
{
    // Any touch keeps the kiosk awake (idle timer).
    if (event->type() == QEvent::TouchBegin || event->type() == QEvent::MouseButtonPress)
        m_model->touched();
    return QQuickView::event(event);
}

void kiosk_view::place_on_primary_screen()
{
    // BQ_WINDOWED: a normal window on a developer's desktop.
    if (qEnvironmentVariableIsSet("BQ_WINDOWED")) {
        resize(1024, 768);
        show();
        return;
    }
    // No setGeometry(primary->geometry()): inside bq-screen-manager the
    // "screen" spans every monitor, and the window would run off the kiosk
    // panel. Fullscreen takes the size the compositor gives.
    if (QScreen *primary = QGuiApplication::primaryScreen())
        setScreen(primary);
    showFullScreen();
}

void kiosk_view::print(const QJsonObject &ticket, std::function<void(bool)> done)
{
    auto send = [this, ticket, done](const QImage &logo) {
        done(ticket_printer::send(m_config.printer, ticket_printer::build(m_api->live(), ticket, logo)));
    };
    const QJsonObject live = m_api->live();
    const QJsonValue logo_id = texts::setting(live, QStringLiteral("ticket.logo"));
    const bool wants_logo = texts::setting(live, QStringLiteral("ticket.fields")).toArray().contains(QStringLiteral("logo"));
    if (logo_id.isDouble() && wants_logo) {
        m_api->fetch_asset(logo_id.toInt(), [send](const QByteArray &bytes) { send(ticket_printer::read_logo(bytes)); });
        return;
    }
    // Let the "printing" line show before the (blocking) write.
    QTimer::singleShot(0, this, [send] { send({}); });
}

void kiosk_view::save_and_quit(const QString &file)
{
    m_autotest_done = true;
    QTimer::singleShot(300, this, [this, file] {
        if (!file.isEmpty() && !grabWindow().save(file))
            qWarning("kiosk: could not save %s", qPrintable(file));
        QGuiApplication::quit();
    });
}

void kiosk_view::autotest_step()
{
    if (m_autotest_done || m_api->live().isEmpty())
        return;
    const QString start_shot = qEnvironmentVariable("BQ_SCREENSHOT_START");
    if (!start_shot.isEmpty()) {
        save_and_quit(start_shot);
        return;
    }
    const QString page = m_model->page();
    const QString idle_shot = qEnvironmentVariable("BQ_SCREENSHOT_IDLE");
    if (!idle_shot.isEmpty()) {
        if (page == QLatin1String("idle"))
            save_and_quit(idle_shot);
        return;
    }
    const QString code = qEnvironmentVariable("BQ_AUTO_SERVICE");
    if (code.isEmpty())
        return;
    if (!m_autotest_started && page == QLatin1String("start") && m_api->online()) {
        m_autotest_started = true;
        const int id = m_model->service_id_for_code(code);
        if (id == 0) {
            qWarning("autotest: no service %s", qPrintable(code));
            save_and_quit({});
            return;
        }
        QTimer::singleShot(0, m_model, [this, id] { m_model->choose_service(id); });
    } else if (m_autotest_started && page == QLatin1String("category")) {
        QTimer::singleShot(0, m_model, [this] { m_model->choose_category(0); });
    } else if (m_autotest_started && ((page == QLatin1String("result") && m_model->print_state() != QLatin1String("printing"))
                                      || page == QLatin1String("message"))) {
        if (page == QLatin1String("message"))
            qWarning("autotest: %s", qPrintable(m_model->message_text()));
        save_and_quit(qEnvironmentVariable("BQ_SCREENSHOT"));
    }
}
