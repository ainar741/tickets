#pragma once

#include <QJsonDocument>
#include <QJsonObject>

// A /live answer for the kiosk and a POST /tickets answer, as the Go API
// sends them (snake_case keys, integer ids).
inline QJsonObject live_fixture()
{
    return QJsonDocument::fromJson(R"({
      "server_time": "2026-12-09T09:00:00+01:00",
      "branch": {"id": 1, "code": "main", "name": {"fr": "Agence principale", "en": "Main branch", "ar": "الوكالة الرئيسية"}, "timezone": "Africa/Algiers", "active": true},
      "services": [{"id": 3, "code": "A", "name": {"fr": "Caisse", "ar": "الصندوق"}, "active": true, "sort_order": 0, "color": "#0B3D91", "icon": null}],
      "priority_categories": [],
      "counters": [],
      "queues": [{"branch_id": 1, "service_id": 3, "waiting_count": 4, "estimated_wait_sec": 1250, "next_tickets": [], "last_call": null}],
      "recent_calls": [],
      "settings": {
        "kiosk.default_language": "fr",
        "brand.name": {"fr": "Banque Test", "en": "Test Bank", "ar": ""},
        "ticket.languages": ["fr", "en"],
        "ticket.fields": ["bankName", "branchName", "header", "number", "service", "dateTime", "queueInfo", "footer", "qr"],
        "ticket.header_text": {"fr": "Bienvenue", "en": "Welcome"},
        "ticket.footer_text": {"fr": "Merci de votre patience", "en": "Thank you for waiting"},
        "ticket.paper_width_mm": "80",
        "ticket.show_position": true,
        "ticket.show_estimated_wait": true,
        "ticket.qr_content": "{branchCode}-{serviceCode}-{number}-{ticketId}"
      },
      "texts": {
        "kiosk.people_waiting": {"fr": "{count} en attente", "en": "{count} waiting", "ar": "{count} في الانتظار"},
        "ticket.number": {"fr": "Votre numéro", "en": "Your number"},
        "ticket.service": {"fr": "Service", "en": "Service"},
        "ticket.people_ahead": {"fr": "Personnes avant vous : {count}", "en": "People ahead of you: {count}"},
        "ticket.estimated_wait": {"fr": "Attente estimée : {minutes} min", "en": "Estimated wait: {minutes} min"},
        "ticket.issued_at": {"fr": "Émis le {date} à {time}", "en": "Issued {date} at {time}"}
      },
      "assets": []
    })").object();
}

inline QJsonObject ticket_fixture()
{
    return QJsonDocument::fromJson(R"({
      "id": 42, "branch_id": 1, "number": "A007", "service_id": 3, "seq": 7, "priority_category_id": null,
      "status": "waiting", "issued_at": "2026-12-09T08:15:00Z", "called_at": null, "serving_at": null,
      "finished_at": null, "counter_id": null, "agent_user_id": null, "recall_count": 0, "miss_count": 0,
      "grace_until": null, "transferred_from_service_id": null, "position": 5, "estimated_wait_sec": 1250
    })").object();
}

// A /live answer with what the kiosk screen reads: three services (one
// inactive, sort_order out of order, one with an icon), two priority
// categories, kiosk / brand / theme settings, and texts that lack Arabic
// for one key.
inline QJsonObject kiosk_live_fixture()
{
    return QJsonDocument::fromJson(R"({
      "server_time": "2026-12-09T09:00:00+01:00",
      "branch": {"id": 1, "code": "main", "name": {"fr": "Agence principale", "ar": "الوكالة الرئيسية"}},
      "services": [
        {"id": 5, "code": "C", "name": {"fr": "Conseil", "en": "Advice", "ar": "استشارة"}, "active": true, "sort_order": 2, "color": null, "icon": null},
        {"id": 3, "code": "A", "name": {"fr": "Caisse", "en": "Cash desk", "ar": "الصندوق"}, "active": true, "sort_order": 0, "color": "#0B3D91", "icon": 9},
        {"id": 4, "code": "B", "name": {"fr": "Fermé", "ar": "مغلق"}, "active": false, "sort_order": 1, "color": null, "icon": null}
      ],
      "priority_categories": [
        {"id": 2, "name": {"fr": "Personnes âgées", "en": "Elderly", "ar": "كبار السن"}},
        {"id": 3, "name": {"fr": "Femmes enceintes", "en": "Pregnant women", "ar": "الحوامل"}}
      ],
      "queues": [
        {"service_id": 3, "waiting_count": 4, "estimated_wait_sec": 600},
        {"service_id": 5, "waiting_count": 0, "estimated_wait_sec": null}
      ],
      "settings": {
        "priority.mode": "categories",
        "kiosk.template": "grid",
        "kiosk.languages": ["fr", "ar", "en"],
        "kiosk.default_language": "fr",
        "kiosk.welcome_text": {"fr": "Bienvenue", "en": "Welcome", "ar": "مرحبا"},
        "kiosk.idle_timeout_sec": 30,
        "kiosk.idle_screen": "logo",
        "kiosk.show_waiting_count": true,
        "kiosk.show_estimated_wait": true,
        "brand.name": {"fr": "Banque Test", "en": "Test Bank", "ar": "بنك تجريبي"},
        "brand.logo": 7,
        "theme.primary": "#112233"
      },
      "texts": {
        "kiosk.people_waiting": {"fr": "{count} en attente", "en": "{count} waiting", "ar": "{count} في الانتظار"},
        "kiosk.estimated_wait": {"fr": "~{minutes} min", "en": "~{minutes} min", "ar": "~{minutes} د"},
        "kiosk.choose_service": {"fr": "Choisissez un service", "en": "Choose a service"}
      },
      "assets": [
        {"id": 7, "kind": "logo", "sha256": "1111111111111111111111111111111111111111111111111111111111111111"},
        {"id": 9, "kind": "icon", "sha256": "2222222222222222222222222222222222222222222222222222222222222222"}
      ]
    })").object();
}

// GET /branches/{id}/status.
inline QJsonObject status_fixture(bool open)
{
    QJsonObject o = QJsonDocument::fromJson(R"({
      "open": true, "reason": null, "enforced": true,
      "server_time": "2026-12-09T08:00:00Z", "local_time": "09:00"
    })").object();
    o.insert(QStringLiteral("open"), open);
    if (!open)
        o.insert(QStringLiteral("reason"), QStringLiteral("outsideHours"));
    return o;
}

// The reference palettes of specs/004-look-refresh/quickstart.md, as theme.*
// settings: "default" (the contract's own), "bna-light", "bna-dark".
inline QJsonObject palette_fixture(const QString &name)
{
    if (name == QLatin1String("bna-light"))
        return QJsonDocument::fromJson(R"({
          "theme.background": "#FFFFFF", "theme.surface": "#EDF2EA", "theme.primary": "#4C8C1E", "theme.accent": "#3E7A17",
          "theme.text": "#404041", "theme.text_on_primary": "#FFFFFF", "theme.text_on_accent": "#FFFFFF", "theme.danger": "#C62828"
        })").object();
    if (name == QLatin1String("bna-dark"))
        return QJsonDocument::fromJson(R"({
          "theme.gradient": "linear", "theme.gradient_angle": 135, "theme.background": "#06210F", "theme.background_end": "#0D3B1C",
          "theme.surface": "#123D22", "theme.primary": "#3E7A17", "theme.primary_end": "#2A5E10", "theme.accent": "#8BD45E",
          "theme.text": "#F2F7EF", "theme.text_on_primary": "#FFFFFF", "theme.text_on_accent": "#0B1F0F",
          "theme.danger": "#F47C80", "theme.text_on_danger": "#1A0505"
        })").object();
    return {};
}

// kiosk_live_fixture() with the theme of a palette, then these settings.
inline QJsonObject live_with_theme(const QString &palette, const QJsonObject &more = {})
{
    QJsonObject live = kiosk_live_fixture();
    QJsonObject settings = live.value(QLatin1String("settings")).toObject();
    const QStringList keys = settings.keys();
    for (const QString &k : keys)
        if (k.startsWith(QLatin1String("theme.")))
            settings.remove(k);
    for (const QJsonObject &o : {palette_fixture(palette), more})
        for (auto it = o.begin(); it != o.end(); ++it)
            settings.insert(it.key(), it.value());
    live.insert(QStringLiteral("settings"), settings);
    return live;
}
