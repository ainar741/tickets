#include "kiosk_model.h"

#include <QColor>
#include <QDateTime>
#include <QJsonArray>
#include <QRegularExpression>
#include <QUrl>
#include <QtMath>
#include <cmath>

#include "catalog.h"
#include "texts.h"

namespace {

const QStringList k_idle_modes{QStringLiteral("logo"), QStringLiteral("background"), QStringLiteral("services")};
const QStringList k_templates{QStringLiteral("grid"), QStringLiteral("list"), QStringLiteral("largeButtons")};
const QStringList k_theme_colors{QStringLiteral("primary"), QStringLiteral("primary_end"), QStringLiteral("accent"),
                                 QStringLiteral("background"), QStringLiteral("background_end"), QStringLiteral("surface"),
                                 QStringLiteral("text"), QStringLiteral("text_on_primary"), QStringLiteral("text_on_accent"),
                                 QStringLiteral("text_on_danger"), QStringLiteral("success"), QStringLiteral("warning"),
                                 QStringLiteral("danger")};
const QStringList k_gradients{QStringLiteral("none"), QStringLiteral("linear"), QStringLiteral("radial")};

// The contract's colours are "#RRGGBB" only, and so are Look.js's.
bool is_color(const QJsonValue &v)
{
    static const QRegularExpression re(QStringLiteral("^#[0-9A-Fa-f]{6}$"));
    return re.match(v.toString()).hasMatch();
}

bool is_angle(const QJsonValue &v)
{
    const double d = v.toDouble(-1);
    return d >= 0 && d <= 359 && d == std::floor(d);
}

// WCAG relative luminance, as Look.luminance (qt-look/Look.js).
double luminance(const QColor &c)
{
    const auto lin = [](double v) { return v <= 0.03928 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
    return 0.2126 * lin(c.redF()) + 0.7152 * lin(c.greenF()) + 0.0722 * lin(c.blueF());
}

int id_of(const QJsonObject &o) { return o.value(QLatin1String("id")).toInt(); }

} // namespace

kiosk_model::kiosk_model(QObject *parent)
    : QObject(parent)
{
    m_back_to_start.setSingleShot(true);
    connect(&m_back_to_start, &QTimer::timeout, this, &kiosk_model::go_start);

    m_request_timeout.setSingleShot(true);
    connect(&m_request_timeout, &QTimer::timeout, this, [this] {
        ++m_request; // the answer, if it still comes, is dropped
        show_message(t(QStringLiteral("kiosk.service_unavailable")));
    });

    m_idle.setSingleShot(true);
    connect(&m_idle, &QTimer::timeout, this, [this] {
        // Not while a ticket is being issued or shown: those pages end by themselves.
        if (m_page == QLatin1String("working") || m_page == QLatin1String("result")) {
            restart_idle();
            return;
        }
        if (m_page == QLatin1String("idle"))
            return; // resting already; a tap wakes it
        go_start(); // the default language for the next customer
        if (idle_mode() != QLatin1String("services")) {
            m_idle.stop();
            set_page(QStringLiteral("idle"));
        }
    });
}

void kiosk_model::apply(const QJsonObject &live, const QJsonObject &status, bool online)
{
    const QString lang_before = lang();
    m_live = live;
    m_status = status;
    if (online != m_online) {
        m_online = online;
        emit onlineChanged();
    }
    if (lang() != lang_before)
        emit langChanged();
    emit contentChanged();
    if (m_page == QLatin1String("start") || m_page == QLatin1String("closed"))
        set_page(start_page());
    if (!m_idle.isActive())
        restart_idle();
}

// ---------------------------------------------------------------- language

QString kiosk_model::default_lang() const
{
    const QJsonArray offered = texts::setting(m_live, QStringLiteral("kiosk.languages")).toArray();
    const QString wanted = texts::setting(m_live, QStringLiteral("kiosk.default_language")).toString();
    if (offered.contains(wanted) || (offered.isEmpty() && !wanted.isEmpty()))
        return wanted;
    return offered.isEmpty() ? QStringLiteral("fr") : offered.first().toString();
}

QString kiosk_model::lang() const
{
    if (!m_lang.isEmpty() && texts::setting(m_live, QStringLiteral("kiosk.languages")).toArray().contains(m_lang))
        return m_lang;
    return default_lang();
}

QString kiosk_model::t(const QString &key, const QMap<QString, QString> &vars) const
{
    return texts::text(m_live, key, lang(), vars);
}

QVariantMap kiosk_model::tx() const
{
    QStringList keys = catalog::text_keys(QStringLiteral("kiosk."));
    const QJsonObject live_texts = m_live.value(QLatin1String("texts")).toObject();
    for (auto it = live_texts.constBegin(); it != live_texts.constEnd(); ++it)
        if (it.key().startsWith(QLatin1String("kiosk.")) && !keys.contains(it.key()))
            keys << it.key();
    QVariantMap out;
    for (const QString &k : std::as_const(keys))
        out.insert(k, t(k));
    return out;
}

QVariantList kiosk_model::languages() const
{
    const QJsonArray offered = texts::setting(m_live, QStringLiteral("kiosk.languages")).toArray();
    if (offered.size() < 2)
        return {};
    QVariantList out;
    for (const QJsonValue &v : offered)
        out << QVariantMap{{QStringLiteral("code"), v.toString()}, {QStringLiteral("label"), catalog::language_label(v.toString())}};
    return out;
}

void kiosk_model::choose_language(const QString &code)
{
    touched();
    if (m_page != QLatin1String("start") && m_page != QLatin1String("closed") && m_page != QLatin1String("idle"))
        return;
    // A language on the idle screen also wakes it.
    wake();
    if (code == lang() || !texts::setting(m_live, QStringLiteral("kiosk.languages")).toArray().contains(code))
        return;
    m_lang = code;
    emit langChanged();
    emit contentChanged();
}

// ---------------------------------------------------------------- content

QString kiosk_model::template_name() const
{
    const QString v = texts::setting(m_live, QStringLiteral("kiosk.template")).toString();
    return k_templates.contains(v) ? v : QStringLiteral("grid");
}

QString kiosk_model::idle_mode() const
{
    const QString v = texts::setting(m_live, QStringLiteral("kiosk.idle_screen")).toString();
    return k_idle_modes.contains(v) ? v : QStringLiteral("logo");
}

QVariantMap kiosk_model::theme() const
{
    // The bank's value when it is valid, otherwise the contract's default.
    const auto pick = [this](const QString &name, auto &&ok) {
        const QString key = QStringLiteral("theme.") + name;
        const QJsonValue v = texts::setting(m_live, key);
        return ok(v) ? v : catalog::setting_default(key);
    };
    QVariantMap out;
    for (const QString &k : k_theme_colors)
        out.insert(k, pick(k, is_color).toString());
    out.insert(QStringLiteral("gradient"), pick(QStringLiteral("gradient"), [](const QJsonValue &v) {
        return k_gradients.contains(v.toString());
    }).toString());
    out.insert(QStringLiteral("gradient_angle"), pick(QStringLiteral("gradient_angle"), is_angle).toInt());
    out.insert(QStringLiteral("glass"), pick(QStringLiteral("glass"), [](const QJsonValue &v) { return v.isBool(); }).toBool());
    out.insert(QStringLiteral("is_light"), luminance(QColor(out.value(QStringLiteral("background")).toString())) > 0.5);
    return out;
}

QString kiosk_model::brand_name() const
{
    return texts::localized(texts::setting(m_live, QStringLiteral("brand.name")), lang(), default_lang());
}

QString kiosk_model::welcome_text() const
{
    return texts::localized(texts::setting(m_live, QStringLiteral("kiosk.welcome_text")), lang(), default_lang());
}

QString kiosk_model::asset_url(const QJsonValue &asset_id) const
{
    if (!asset_id.isDouble() || !m_asset_path_fn)
        return {};
    const QString path = m_asset_path_fn(asset_id.toInt());
    return path.isEmpty() ? QString() : QUrl::fromLocalFile(path).toString();
}

QString kiosk_model::logo_url() const
{
    const QString logo = asset_url(texts::setting(m_live, QStringLiteral("brand.logo")));
    return logo.isEmpty() ? asset_url(texts::setting(m_live, QStringLiteral("brand.logo_mono"))) : logo;
}

QString kiosk_model::background_url() const
{
    return asset_url(texts::setting(m_live, QStringLiteral("brand.background")));
}

int kiosk_model::font_asset(const QString &script) const
{
    return texts::setting(m_live, QStringLiteral("brand.font_") + script).toInt();
}

void kiosk_model::set_fonts(const QString &latin, const QString &arabic)
{
    if (latin == m_font_latin && arabic == m_font_arabic)
        return;
    m_font_latin = latin;
    m_font_arabic = arabic;
    emit contentChanged();
}

QString kiosk_model::font_family() const
{
    // Arabic text in the bank's Arabic font; without one, the Latin font
    // (Qt takes the Arabic glyphs from a system font).
    return rtl() && !m_font_arabic.isEmpty() ? m_font_arabic : m_font_latin;
}

QList<int> kiosk_model::wanted_assets() const
{
    QList<int> ids;
    for (const char *key : {"brand.logo", "brand.logo_mono", "brand.background", "brand.font_latin", "brand.font_arabic", "ticket.logo"}) {
        const QJsonValue v = texts::setting(m_live, QLatin1String(key));
        if (v.isDouble() && !ids.contains(v.toInt()))
            ids << v.toInt();
    }
    for (const QJsonValue &v : m_live.value(QLatin1String("services")).toArray()) {
        const QJsonObject s = v.toObject();
        const QJsonValue icon = s.value(QLatin1String("icon"));
        if (s.value(QLatin1String("active")).toBool(true) && icon.isDouble() && !ids.contains(icon.toInt()))
            ids << icon.toInt();
    }
    return ids;
}

QString kiosk_model::meta_text(int waiting_count, const QJsonValue &wait_sec) const
{
    QStringList info;
    if (texts::setting(m_live, QStringLiteral("kiosk.show_waiting_count")).toBool(true))
        info << t(QStringLiteral("kiosk.people_waiting"), {{QStringLiteral("count"), QString::number(waiting_count)}});
    if (texts::setting(m_live, QStringLiteral("kiosk.show_estimated_wait")).toBool(false) && wait_sec.isDouble())
        info << t(QStringLiteral("kiosk.estimated_wait"),
                  {{QStringLiteral("minutes"), QString::number(qCeil(wait_sec.toDouble() / 60.0))}});
    return info.join(QStringLiteral("  ·  "));
}

QJsonObject kiosk_model::service(int service_id) const
{
    for (const QJsonValue &v : m_live.value(QLatin1String("services")).toArray())
        if (id_of(v.toObject()) == service_id)
            return v.toObject();
    return {};
}

QString kiosk_model::service_code(int service_id) const
{
    return service(service_id).value(QLatin1String("code")).toString();
}

int kiosk_model::service_id_for_code(const QString &code) const
{
    for (const QJsonValue &v : m_live.value(QLatin1String("services")).toArray())
        if (v.toObject().value(QLatin1String("code")).toString() == code)
            return id_of(v.toObject());
    return 0;
}

QVariantList kiosk_model::services() const
{
    QList<QJsonObject> active;
    for (const QJsonValue &v : m_live.value(QLatin1String("services")).toArray())
        if (v.toObject().value(QLatin1String("active")).toBool(true))
            active << v.toObject();
    std::stable_sort(active.begin(), active.end(), [](const QJsonObject &a, const QJsonObject &b) {
        return a.value(QLatin1String("sort_order")).toInt() < b.value(QLatin1String("sort_order")).toInt();
    });
    QHash<int, QJsonObject> queues;
    for (const QJsonValue &q : m_live.value(QLatin1String("queues")).toArray())
        queues.insert(q.toObject().value(QLatin1String("service_id")).toInt(), q.toObject());

    QVariantList out;
    for (const QJsonObject &s : std::as_const(active)) {
        const QJsonObject q = queues.value(id_of(s));
        const QString color = s.value(QLatin1String("color")).toString();
        out << QVariantMap{
            {QStringLiteral("id"), id_of(s)},
            {QStringLiteral("code"), s.value(QLatin1String("code")).toString()},
            {QStringLiteral("name"), texts::localized(s.value(QLatin1String("name")), lang(), default_lang())},
            {QStringLiteral("color"), QColor::isValidColorName(color) ? color : QString()},
            {QStringLiteral("icon_url"), asset_url(s.value(QLatin1String("icon")))},
            {QStringLiteral("meta"), meta_text(q.value(QLatin1String("waiting_count")).toInt(),
                                               q.value(QLatin1String("estimated_wait_sec")))},
        };
    }
    return out;
}

bool kiosk_model::asks_priority() const
{
    // The bank may keep its categories while priority.mode is "none": nothing to ask then.
    return texts::setting(m_live, QStringLiteral("priority.mode")).toString(QStringLiteral("none")) != QLatin1String("none")
        && !m_live.value(QLatin1String("priority_categories")).toArray().isEmpty();
}

QVariantList kiosk_model::categories() const
{
    if (!asks_priority())
        return {};
    const QJsonArray list = m_live.value(QLatin1String("priority_categories")).toArray();
    // The first choice takes a normal ticket.
    QVariantList out{QVariantMap{{QStringLiteral("id"), 0}, {QStringLiteral("name"), t(QStringLiteral("kiosk.take_ticket"))}}};
    for (const QJsonValue &c : list)
        out << QVariantMap{{QStringLiteral("id"), id_of(c.toObject())},
                           {QStringLiteral("name"), texts::localized(c.toObject().value(QLatin1String("name")), lang(), default_lang())}};
    return out;
}

QString kiosk_model::chosen_service_name() const
{
    return texts::localized(service(m_chosen_service).value(QLatin1String("name")), lang(), default_lang());
}

QString kiosk_model::closed_text() const
{
    return t(QStringLiteral("kiosk.branch_closed"));
}

QString kiosk_model::opens_at_text() const
{
    if (start_page() != QLatin1String("closed"))
        return {};
    // The first opening of hours.weekly after now, on the server's clock:
    // the weekday from /live server_time (in the branch's offset), the time
    // of day from the status's local_time.
    const QJsonObject weekly = texts::setting(m_live, QStringLiteral("hours.weekly")).toObject();
    const QDateTime server = QDateTime::fromString(m_live.value(QLatin1String("server_time")).toString(), Qt::ISODateWithMs);
    if (!server.isValid())
        return {};
    QString now = m_status.value(QLatin1String("local_time")).toString();
    if (now.isEmpty())
        now = server.time().toString(QStringLiteral("HH:mm"));
    const int today = server.date().dayOfWeek() % 7; // 0 = Sunday, as in hours.weekly
    for (int d = 0; d < 7; ++d) {
        for (const QJsonValue &r : weekly.value(QString::number((today + d) % 7)).toArray()) {
            const QString from = r.toObject().value(QLatin1String("from")).toString();
            if (d > 0 || from > now)
                return t(QStringLiteral("kiosk.opens_at"), {{QStringLiteral("time"), from}});
        }
    }
    return {};
}

// ---------------------------------------------------------------- pages

QString kiosk_model::start_page() const
{
    if (!m_status.isEmpty() && !m_status.value(QLatin1String("open")).toBool(true))
        return QStringLiteral("closed");
    return QStringLiteral("start");
}

void kiosk_model::set_page(const QString &page)
{
    if (page == m_page)
        return;
    m_page = page;
    emit pageChanged();
}

void kiosk_model::go_start()
{
    m_back_to_start.stop();
    m_request_timeout.stop();
    ++m_request;
    m_chosen_service = 0;
    const bool lang_reset = !m_lang.isEmpty() && m_lang != default_lang();
    m_lang.clear();
    if (lang_reset)
        emit langChanged();
    emit contentChanged();
    set_page(start_page());
    restart_idle();
}

void kiosk_model::restart_idle()
{
    int ms = m_durations.idle_ms;
    if (ms < 0)
        ms = qMax(10, texts::setting(m_live, QStringLiteral("kiosk.idle_timeout_sec")).toInt(30)) * 1000;
    m_idle.start(ms);
}

void kiosk_model::touched()
{
    if (m_page != QLatin1String("idle"))
        restart_idle();
}

void kiosk_model::wake()
{
    if (m_page != QLatin1String("idle"))
        return;
    set_page(start_page());
    restart_idle();
}

void kiosk_model::choose_service(int service_id)
{
    restart_idle();
    if (m_page != QLatin1String("start"))
        return; // closed, or a request is already on its way
    const QJsonObject s = service(service_id);
    if (s.isEmpty() || !s.value(QLatin1String("active")).toBool(true)) {
        show_message(t(QStringLiteral("kiosk.service_unavailable")));
        return;
    }
    if (!m_online) {
        show_message(t(QStringLiteral("kiosk.offline")));
        return;
    }
    m_chosen_service = service_id;
    if (!asks_priority()) {
        issue(service_id, 0);
        return;
    }
    emit contentChanged(); // chosen_service_name
    set_page(QStringLiteral("category"));
}

void kiosk_model::choose_category(int priority_category_id)
{
    restart_idle();
    if (m_page != QLatin1String("category"))
        return;
    issue(m_chosen_service, priority_category_id);
}

void kiosk_model::back()
{
    if (m_page == QLatin1String("category"))
        go_start();
}

void kiosk_model::ok()
{
    if (m_page == QLatin1String("result") || m_page == QLatin1String("message"))
        go_start();
}

void kiosk_model::issue(int service_id, int priority_category_id)
{
    set_page(QStringLiteral("working"));
    const int request = ++m_request;
    m_request_timeout.start(m_durations.request_ms);
    if (!m_issue_fn) {
        on_issued({false, {}, QStringLiteral("offline")});
        return;
    }
    m_issue_fn(service_id, priority_category_id, lang(), [this, request](const issue_answer &answer) {
        if (request != m_request || m_page != QLatin1String("working"))
            return; // too late: the customer has gone
        on_issued(answer);
    });
}

void kiosk_model::on_issued(const issue_answer &answer)
{
    m_request_timeout.stop();
    if (!answer.ok) {
        static const QMap<QString, QString> messages{
            {QStringLiteral("branch_closed"), QStringLiteral("kiosk.branch_closed")},
            {QStringLiteral("branch_inactive"), QStringLiteral("kiosk.branch_closed")},
            {QStringLiteral("daily_limit_reached"), QStringLiteral("kiosk.daily_limit_reached")},
            {QStringLiteral("service_inactive"), QStringLiteral("kiosk.service_unavailable")},
            {QStringLiteral("offline"), QStringLiteral("kiosk.offline")},
        };
        show_message(t(messages.value(answer.error_code, QStringLiteral("kiosk.service_unavailable"))));
        return;
    }
    const QJsonObject &ticket = answer.ticket;
    m_ticket_number = ticket.value(QLatin1String("number")).toString();
    m_ticket_service = texts::localized(service(ticket.value(QLatin1String("service_id")).toInt(m_chosen_service))
                                            .value(QLatin1String("name")),
                                        lang(), default_lang());
    QStringList info;
    const QJsonValue position = ticket.value(QLatin1String("position"));
    if (position.isDouble() && texts::setting(m_live, QStringLiteral("kiosk.show_waiting_count")).toBool(true))
        info << t(QStringLiteral("kiosk.people_waiting"), {{QStringLiteral("count"), QString::number(qMax(0, position.toInt() - 1))}});
    const QJsonValue wait = ticket.value(QLatin1String("estimated_wait_sec"));
    if (wait.isDouble() && texts::setting(m_live, QStringLiteral("kiosk.show_estimated_wait")).toBool(false))
        info << t(QStringLiteral("kiosk.estimated_wait"), {{QStringLiteral("minutes"), QString::number(qCeil(wait.toDouble() / 60.0))}});
    m_ticket_meta = info.join(QStringLiteral("  ·  "));
    m_print_state = QStringLiteral("printing");
    emit ticketChanged();
    set_page(QStringLiteral("result"));

    const int request = m_request;
    auto printed = [this, request](bool ok) {
        if (request != m_request || m_page != QLatin1String("result"))
            return;
        m_print_state = ok ? QStringLiteral("printed") : QStringLiteral("failed");
        emit ticketChanged();
        m_back_to_start.start(ok ? m_durations.result_ms : m_durations.result_unprinted_ms);
    };
    if (m_print_fn)
        m_print_fn(ticket, printed);
    else
        printed(false);
}

void kiosk_model::show_message(const QString &text)
{
    m_message_text = text;
    emit ticketChanged();
    set_page(QStringLiteral("message"));
    m_back_to_start.start(m_durations.message_ms);
}
