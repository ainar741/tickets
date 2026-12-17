#pragma once

#include <QJsonObject>
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>
#include <functional>

// The kiosk screen without its drawing (specs/003-kiosk/data-model.md,
// "Screen model"). It holds which page shows and why, the timers that move
// between pages, the customer's language, and everything the pages show,
// already in that language. QML (qml/Main.qml) only draws these properties
// and calls the invokables; the network and the printer are reached through
// the two functions the app sets (issue_fn, print_fn), so tests run it
// without either.
//
// Pages: start (or closed, when the branch is closed) -> category (only when
// priority.mode is on and the bank has categories) -> working -> result or message -> start.
// After kiosk.idle_timeout_sec without a touch: idle (the bank's welcome
// screen, kiosk.idle_screen), in the default language, until a tap wakes it.
class kiosk_model : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString page READ page NOTIFY pageChanged)
    Q_PROPERTY(QString lang READ lang NOTIFY langChanged)
    Q_PROPERTY(bool rtl READ rtl NOTIFY langChanged)
    Q_PROPERTY(bool online READ online NOTIFY onlineChanged)
    // Every kiosk.* text in the current language: kiosk.tx["kiosk.ok"].
    Q_PROPERTY(QVariantMap tx READ tx NOTIFY contentChanged)
    Q_PROPERTY(QVariantList languages READ languages NOTIFY contentChanged)
    Q_PROPERTY(QString template_name READ template_name NOTIFY contentChanged)
    // kiosk.idle_screen: logo, background or services (unknown: logo).
    Q_PROPERTY(QString idle_mode READ idle_mode NOTIFY contentChanged)
    // The bank's look, the contract's default for each missing or bad value: 13
    // colours, gradient, gradient_angle, glass and is_light (what qt-look's items
    // take; specs/004-look-refresh/data-model.md §2).
    Q_PROPERTY(QVariantMap theme READ theme NOTIFY contentChanged)
    Q_PROPERTY(QString brand_name READ brand_name NOTIFY contentChanged)
    Q_PROPERTY(QString welcome_text READ welcome_text NOTIFY contentChanged)
    // file:// URLs of the cached images; empty until downloaded and verified.
    Q_PROPERTY(QString logo_url READ logo_url NOTIFY contentChanged)
    Q_PROPERTY(QString background_url READ background_url NOTIFY contentChanged)
    // The font for the current script (the view always sets one).
    Q_PROPERTY(QString font_family READ font_family NOTIFY contentChanged)
    Q_PROPERTY(QVariantList services READ services NOTIFY contentChanged)
    Q_PROPERTY(QVariantList categories READ categories NOTIFY contentChanged)
    Q_PROPERTY(QString chosen_service_name READ chosen_service_name NOTIFY contentChanged)
    Q_PROPERTY(QString closed_text READ closed_text NOTIFY contentChanged)
    Q_PROPERTY(QString opens_at_text READ opens_at_text NOTIFY contentChanged)
    Q_PROPERTY(QString ticket_number READ ticket_number NOTIFY ticketChanged)
    Q_PROPERTY(QString ticket_service READ ticket_service NOTIFY ticketChanged)
    Q_PROPERTY(QString ticket_meta READ ticket_meta NOTIFY ticketChanged)
    // "printing", "printed" or "failed".
    Q_PROPERTY(QString print_state READ print_state NOTIFY ticketChanged)
    Q_PROPERTY(QString message_text READ message_text NOTIFY ticketChanged)

public:
    // What the server answered to a ticket request: the ticket, or the
    // error code ("branch_closed", "daily_limit_reached", "offline"...).
    struct issue_answer {
        bool ok = false;
        QJsonObject ticket;
        QString error_code;
    };
    using issue_fn_t = std::function<void(int service_id, int priority_category_id, const QString &lang,
                                          std::function<void(const issue_answer &)> done)>;
    // Prints the ticket; done(true) when it went to the printer.
    using print_fn_t = std::function<void(const QJsonObject &ticket, std::function<void(bool)> done)>;

    // How long pages stay (ms). Tests shorten them.
    struct durations_t {
        int result_ms = 8000;            // after a printed ticket
        int result_unprinted_ms = 20000; // after a print failure
        int message_ms = 5000;
        int request_ms = 10000;          // no answer: "service unavailable"
        int idle_ms = -1;                // -1: kiosk.idle_timeout_sec
    };

    explicit kiosk_model(QObject *parent = nullptr);

    void set_issue_fn(issue_fn_t fn) { m_issue_fn = std::move(fn); }
    void set_print_fn(print_fn_t fn) { m_print_fn = std::move(fn); }
    void set_durations(const durations_t &d) { m_durations = d; }
    // The local file of an asset id, empty while it is not cached (asset_store).
    void set_asset_path_fn(std::function<QString(int)> fn) { m_asset_path_fn = std::move(fn); }
    // The families of the loaded bank fonts (brand.font_latin, brand.font_arabic).
    void set_fonts(const QString &latin, const QString &arabic);
    // An asset finished downloading: images may show now.
    void assets_changed() { emit contentChanged(); }

    // The asset ids the screen and the printed ticket use: brand logo, mono
    // logo, background, fonts, ticket logo, active services' icons.
    QList<int> wanted_assets() const;
    // brand.font_latin and brand.font_arabic (0: none).
    int font_asset(const QString &script) const;

    // The server's state: /live, the branch status, and whether the server
    // can be reached. Called on every change.
    void apply(const QJsonObject &live, const QJsonObject &status, bool online);

    QString page() const { return m_page; }
    QString lang() const;
    bool rtl() const { return lang() == QLatin1String("ar"); }
    bool online() const { return m_online; }
    QVariantMap tx() const;
    QVariantList languages() const;
    QString template_name() const;
    QString idle_mode() const;
    QVariantMap theme() const;
    QString brand_name() const;
    QString welcome_text() const;
    QString logo_url() const;
    QString background_url() const;
    QString font_family() const;
    QVariantList services() const;
    QVariantList categories() const;
    QString chosen_service_name() const;
    QString closed_text() const;
    QString opens_at_text() const;
    QString ticket_number() const { return m_ticket_number; }
    QString ticket_service() const { return m_ticket_service; }
    QString ticket_meta() const { return m_ticket_meta; }
    QString print_state() const { return m_print_state; }
    QString message_text() const { return m_message_text; }

    // The text key in the current language, {placeholders} filled.
    QString t(const QString &key, const QMap<QString, QString> &vars = {}) const;
    // The bank's default language (the first offered one when the setting
    // names a language the kiosk does not offer).
    QString default_lang() const;
    // The service's code ("A") for its id; empty when unknown.
    QString service_code(int service_id) const;
    int service_id_for_code(const QString &code) const;

    Q_INVOKABLE void choose_language(const QString &code);
    Q_INVOKABLE void choose_service(int service_id);
    Q_INVOKABLE void choose_category(int priority_category_id);
    Q_INVOKABLE void back();
    Q_INVOKABLE void ok();
    // Any touch on the screen: the idle time starts again.
    Q_INVOKABLE void touched();
    // A tap on the idle screen: back to the start (or closed) page, no ticket.
    Q_INVOKABLE void wake();

signals:
    void pageChanged();
    void langChanged();
    void onlineChanged();
    void contentChanged();
    void ticketChanged();

private:
    QJsonObject service(int service_id) const;
    QString start_page() const;
    void set_page(const QString &page);
    void go_start();
    // Priority handling is on (priority.mode) and the bank has categories to choose from.
    bool asks_priority() const;
    void issue(int service_id, int priority_category_id);
    void on_issued(const issue_answer &answer);
    void show_message(const QString &text);
    void restart_idle();
    QString meta_text(int waiting_count, const QJsonValue &wait_sec) const;
    QString asset_url(const QJsonValue &asset_id) const;

    issue_fn_t m_issue_fn;
    print_fn_t m_print_fn;
    std::function<QString(int)> m_asset_path_fn;
    QString m_font_latin;
    QString m_font_arabic;
    durations_t m_durations;
    QJsonObject m_live;
    QJsonObject m_status;
    bool m_online = false;
    QString m_page = QStringLiteral("start");
    QString m_lang; // chosen by the customer; empty: the default language
    int m_chosen_service = 0;
    int m_request = 0; // increases with each request; a late answer is dropped
    QString m_ticket_number;
    QString m_ticket_service;
    QString m_ticket_meta;
    QString m_print_state;
    QString m_message_text;
    QTimer m_back_to_start; // result, message
    QTimer m_request_timeout;
    QTimer m_idle;
};
