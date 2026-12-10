# Data model: Kiosk screen (003-kiosk)

The kiosk stores no business data. This file describes the state it holds in memory, the one
file it saves, and the screen's state machine. Field names are the API's (snake_case).

## Server state (in `api_client`, from `GET /live?client=kiosk` and the branch status)

| Part | Source | Used for |
|------|--------|----------|
| `services[]` | `/live` | `{id, code, name{fr,en,ar}, active, sort_order, color, icon}`. Active ones become buttons, ordered by `sort_order`. |
| `queues[]` | `/live` | `{service_id, waiting_count, estimated_wait_sec}`. The meta line on each button. |
| `priority_categories[]` | `/live` | `{id, name{…}, …}`. Not empty: the category page shows after the service. |
| `settings` | `/live` | Effective `kiosk.*`, `brand.*`, `theme.*`, `hours.*` and `ticket.*` values. A missing key falls back to the embedded `contracts/settings.json` default. |
| `texts` | `/live` | `{key: {lang: text}}`. A missing key or language falls back to the default language, then to the embedded `contracts/strings.json` default. |
| `assets[]` | `/live` | `{id, kind, sha256, …}`. Turns an asset id into the sha256 to fetch and verify. |
| `server_time` | `/live` | Server clock (fallback when there is no status). |
| status | `GET /branches/{id}/status` | `{open, reason, local_time, …}`. The closed page and the time for the next opening. |

## Saved state: `<data_dir>/state.json`

```json
{ "version": 1, "saved_at": "<server_time>", "live": { … }, "status": { … } }
```

- `data_dir` is `QStandardPaths::AppDataLocation`, or `$BQ_KIOSK_DATA` when set.
- It is written after every good `/live` or status read, to a temporary file that is then
  renamed into place.
- It is read once, in `api_client::start()`, before connecting.
- A missing file, a JSON error, `version != 1` or no `live` object: the file is ignored.

## Asset cache: `<cache_dir>/<sha256>`

- `cache_dir` is `QStandardPaths::CacheLocation`, or `$BQ_KIOSK_CACHE` when set.
- Downloads go to `<sha256>.part`. The file is renamed only when its sha256 matches; on a
  mismatch the `.part` is deleted and retried with backoff.
- A file named by a sha256 that no saved or live state references is deleted after each
  state change.

## Screen model (`kiosk_model`, exposed to QML as `kiosk`)

### Pages

```text
            ┌───────────── idle timeout ───────────────┐
            ▼                                          │
  idle ──touch──► start ──tap service──► (categories?) │
                    ▲  │                  │ yes        │
                    │  │ no               ▼            │
                    │  │              category ─back──►start
                    │  ▼                  │ tap
                    │ working ◄───────────┘
                    │  │ issued            │ refused / offline / no answer in 10 s
                    │  ▼                   ▼
                    ├─ result (8 s; 20 s if not printed; OK)   message (5 s)
                    └──────────────────────────────────────────────┘
  closed: replaces start while status.open == false (start content otherwise identical)
```

| Page | Shown when | Leaves on |
|------|-----------|-----------|
| `idle` | The idle timeout passes on any page except `working` and `result`, and `kiosk.idle_screen` is not `services`. | Any touch → `start` (`closed` while closed); a language button also sets the language |
| `start` | Default | A service tap |
| `closed` | `start` would show, but the status says the branch is closed | The status opens it again |
| `category` | A service tap while priority categories exist | A choice → `working`; "back" or idle → `start` |
| `working` | A request is pending (taps are ignored) | Answer → `result` or `message` |
| `result` | Ticket issued | 8 s (printed) or 20 s (not printed), or "OK" → `start` |
| `message` | Refusal, offline, or no answer within 10 s | 5 s → `start` |

Every return to `start` resets `lang` to the default language.

### Properties (read-only for QML unless noted)

| Property | Type | Meaning |
|----------|------|---------|
| `page` | string | One of the pages above |
| `lang` | string | Current language |
| `rtl` | bool | `lang == "ar"` |
| `languages` | list | `[{code, label}]` in the bank's order. Empty when the kiosk offers one language. |
| `template_name` | string | `grid`, `list` or `largeButtons` (unknown → `grid`) |
| `idle_mode` | string | `logo`, `background` or `services` (unknown → `logo`) |
| `theme` | map | `primary, accent, background, surface, text, text_on_primary, text_on_accent, success, warning, danger`. Each one is the effective value or the contract default. |
| `brand_name` | string | `brand.name` in `lang` |
| `welcome_text` | string | `kiosk.welcome_text` in `lang` |
| `logo_url`, `background_url` | url | `file://` URL in the cache, or empty |
| `font_latin`, `font_arabic` | string | Loaded font family, or empty (system font) |
| `services` | list | `[{id, code, name, color, icon_url, meta}]`, active only, in order. `meta` holds the waiting count and estimate, already in `lang`. |
| `categories` | list | `[{id, name}]`, with "normal" first (`id` 0, text `kiosk.take_ticket`) |
| `online` | bool | Offline marker |
| `closed_text`, `opens_at_text` | string | Closed page texts |
| `ticket_number`, `ticket_service`, `ticket_meta` | string | Result page |
| `message_text` | string | Message page |
| `tx` | map | Every `kiosk.*` text in `lang`, filled with fallbacks: `kiosk.tx["kiosk.ok"]` |
| `chosen_service_name` | string | Title of the category page |
| `print_state` | string | `printing`, `printed` or `failed` (replaces `printed`) |

### Invokables

`choose_language(code)`, `choose_service(id)`, `choose_category(id)`,
`back()`, `ok()`, `touched()` (any touch: restarts the idle timer), `wake()` (a tap on the
idle screen: back to `start`, or `closed` while closed, without a ticket).

### Rules carried from the spec

- Only one request at a time. `choose_service` and `choose_category` do nothing while the
  page is `working`. An answer that arrives after the page has moved on, or after 10 s, is
  dropped.
- A service tap while offline goes straight to `message` with `kiosk.offline` (FR-042).
- Refusal codes map to texts:
  - `branch_closed` and `branch_inactive` → `kiosk.branch_closed`
  - `daily_limit_reached` → `kiosk.daily_limit_reached`
  - `service_inactive` → `kiosk.service_unavailable`
  - `offline` → `kiosk.offline`
  - anything else → `kiosk.service_unavailable`
- `ticket_meta`: "people ahead" (`position - 1`) when `kiosk.show_waiting_count` is on, and
  "estimated wait" when `kiosk.show_estimated_wait` is on. jiro's screen ignored the first
  setting.
- Durations (8 s, 20 s, 5 s, 10 s and the idle timeout) can be changed through a test hook,
  so tests don't wait in real time.
