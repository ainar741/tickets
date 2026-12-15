# Contract: kiosk interfaces (003-kiosk)

Earlier epics own the API, events, settings and texts the kiosk uses, in `contracts/`. This
file lists only what this epic adds or relies on.

## 1. Text catalog additions (`contracts/strings.json`)

These are additive, with audience `["kiosk"]`. They go in their own commit, which jiro
agrees to before kiosk code uses them (Principle I).

| key | max_length | fr | en | ar |
|-----|-----------|----|----|----|
| `kiosk.note_number` | 64 | Notez votre numéro | Please note your number | يرجى تدوين رقمك |
| `kiosk.ok` | 16 | OK | OK | حسناً |

Until the Go API serves them in `/live.texts`, the kiosk shows the defaults it embeds from
`contracts/strings.json` (research R3).

## 2. What the kiosk reads from the API (unchanged, for reference)

| Call | Use |
|------|-----|
| `GET /events` (SSE) | Any event, then one `/live` read. A stream silent for 45 s counts as lost. |
| `GET /live?client=kiosk&branch_id={id}` | The whole state (data-model.md) |
| `GET /branches` | Finds the branch when `kiosk.conf` leaves `branch_id` empty |
| `GET /branches/{id}/status` | Open or closed, and the local time. Read every 60 s (research R10). |
| `POST /tickets {branch_id, service_id, priority_category_id?, lang}` | 201 returns the ticket. A 409 `{error:{code}}` is mapped in data-model.md. |
| `GET /assets/{id}/file` | Images and fonts, checked against `assets[].sha256` |

## 3. Local configuration (unchanged)

`/etc/bank-queue/kiosk.conf`, or the file named by `$BQ_KIOSK_CONFIG`:

```ini
[kiosk]
server=http://127.0.0.1:8080
branch_id=
printer=/dev/ticket-printer
```

New environment variables, for development and tests only:

| Variable | Default | Purpose |
|----------|---------|---------|
| `BQ_KIOSK_DATA` | `~/.local/share/ticket-reservation` | Folder for `state.json` |
| `BQ_KIOSK_CACHE` | `~/.cache/ticket-reservation` | Asset cache |
| `BQ_SKIP_WIZARD` | (unset) | Existing: go straight to the kiosk |
| `BQ_SCREENSHOT_START` | (unset) | Existing: save the start page once the state is read, then quit |
| `BQ_AUTO_SERVICE`, `BQ_SCREENSHOT` | (unset) | Existing: take a ticket for this service code, save the result page, then quit |
| `BQ_KIOSK_LANG` | (unset) | New: start in this language (for right-to-left screenshots) |

The headless hooks keep their names and behaviour, so jiro's run against a live API still
works. The new screen produces the screenshots with `QQuickWindow::grabWindow()`.

## 4. QML ↔ C++ boundary

The context property `kiosk` (`kiosk_model`), with its properties and invokables as listed
in [data-model.md](../data-model.md#screen-model-kiosk_model-exposed-to-qml-as-kiosk). QML
never calls the network or the printer, and holds no timers that decide which page shows.
