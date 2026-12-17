# ticket-reservation: the setup wizard and the kiosk

The app on the branch's touchscreen. `bq-screen-manager` starts it on the touch output
(or `cage` alone on a single-screen machine).

- **First boot:** the setup wizard (Qt Widgets) shows the machine's addresses and the
  local apps. Once it is done (`~/.local/share/ticket-reservation/wizard-done`), the app
  goes straight to the kiosk.
- **The kiosk** is a Qt Quick screen. Customers choose a language and a service (and a
  priority category, when the bank has some and `priority.mode` is not `none`), get a number, and a ticket is printed.
  Spec: [specs/003-kiosk](../../specs/003-kiosk/spec.md).

```
Go API ──GET /events (SSE)──────▶ api_client ──▶ kiosk_model (C++) ──▶ QML pages
       ──GET /live?client=kiosk─▶ (read on connect and after each event)
       ──GET /branches/{id}/status (every 60 s: open or closed, next opening)
       ◀─POST /tickets─────────── a service tap ──▶ ticket_printer ──▶ /dev/ticket-printer
       ──GET /assets/{id}/file──▶ asset_store (sha256-checked cache: logo, icons, fonts)
```

- **Everything the bank chooses comes from the server**: the layout (`kiosk.template`:
  grid, list or large buttons), colours (`theme.*`), the name, logo, background and fonts
  (`brand.*`), the welcome text, the languages, every text (`kiosk.*`), the idle screen,
  the ticket layout (`ticket.*`). The code holds no colour, wording or logo; the copies of
  [settings.json](../../contracts/settings.json) and [strings.json](../../contracts/strings.json)
  built into the app give the defaults when the server has none.
- **Look.** Dark glass, drawn with the items the TV uses too ([qt-look](../../qt-look), rules in
  [look-rendering.md](../../specs/004-look-refresh/contracts/look-rendering.md)): the bank's
  background or gradient, glass cards (solid when `theme.glass` is off), and service buttons
  edged in the service's colour. Without bank fonts, the bundled IBM Plex Sans and Plex Sans
  Arabic. Shadows and glows need a GPU: the offscreen screenshots below don't show them.
- **Languages.** Arabic, French and English, as the bank offers them; Arabic is shown right
  to left. After each ticket, message or idle time, the next customer starts in the
  bank's default language. Printed tickets are in French and/or English, never Arabic.
- **Ticket screen.** The number stays 8 s with an "OK" button. If printing fails, the
  screen says so, asks the customer to note the number, and stays 20 s.
- **Refusals.** Branch closed, daily limit reached, service unavailable, no answer within
  10 s, or offline: each gives its own text for 5 s. One tap gives at most one ticket.
- **Closed.** While the branch is closed, the kiosk shows it and the next opening time
  (server's clock), and offers no service.
- **Idle.** After `kiosk.idle_timeout_sec` (at least 10 s) without a touch, the bank's
  idle screen (`kiosk.idle_screen`: logo, background, or the services). A tap wakes it.
- **Offline.** The last known state stays on screen, also across restarts
  (`state.json`), with an offline strip. Reconnects after 1 s, 2 s, 4 s … at most 30 s;
  45 s without a byte on the stream counts as lost. A failed `/live` read is retried
  the same way.

## Build and test

Qt 6.8 or later (Debian 13: `qt6-base-dev qt6-declarative-dev`), CMake 3.21+.

```bash
cmake -S apps/ticket-reservation -B apps/ticket-reservation/build
cmake --build apps/ticket-reservation/build -j
QT_QPA_PLATFORM=offscreen ctest --test-dir apps/ticket-reservation/build --output-on-failure
```

Or `dev/check-all.sh kiosk`. The seven suites run offscreen with no server and no printer:

| Suite | Covers |
|---|---|
| `tst_texts` | settings and texts with their fallbacks, never Arabic on tickets |
| `tst_ticket_printer` | ESC/POS bytes, ticket blocks, code page (`’ € œ`) |
| `tst_api_client` | `/live`, `/events`, saved state, retries, against a local fake server |
| `tst_asset_store` | the sha256-checked cache |
| `tst_kiosk_model` | every page, timing, refusal, language, layout and idle rule |
| `tst_qml_pages` | each page loads with no QML warning, in every layout, palette, gradient and glass setting, in fr and ar; what matters fits the screen |
| `tst_look` | the shared look rules (`qt-look`), contrast included |

`tst_api_client` also runs its live-API cases with `BQ_API_URL=http://127.0.0.1:8080`
(`dev/go-api.sh up`).

The ISO build compiles the app in a Debian 13 container (`build-iso.sh` →
`build-qt-apps.sh`), so the installed system uses Debian's Qt.

## Run it on a workstation

```bash
dev/go-api.sh up                                   # the Go API on :8080 (admin / demo)
printf '[kiosk]\nserver=http://127.0.0.1:8080\nprinter=/tmp/ticket.bin\n' > /tmp/kiosk.conf
BQ_KIOSK_CONFIG=/tmp/kiosk.conf BQ_SKIP_WIZARD=1 BQ_WINDOWED=1 apps/ticket-reservation/build/ticket-reservation
```

The printed bytes go to `/tmp/ticket.bin`. Change the kiosk settings, texts and look in
the admin dashboard (`cd admin && npm run dev`, then http://localhost:5173/admin/): the
kiosk follows within a few seconds.

## Configuration

`/etc/bank-queue/kiosk.conf` (written by `scripts/main.sh`), or the file named by
`$BQ_KIOSK_CONFIG`:

```ini
[kiosk]
server=http://127.0.0.1:8080   ; the Go API
branch_id=                     ; empty: the server's only (or first) branch
printer=/dev/ticket-printer    ; ESC/POS printer device or file; empty: no printer
```

The `kiosk` user is in group `lp`, so it can write to the USB printer.
`/dev/ticket-printer` is a link made by [90-bq-printer.rules](../../cage/90-bq-printer.rules).

### Environment variables (development and tests)

| Variable | Default | Purpose |
|---|---|---|
| `BQ_KIOSK_CONFIG` | `/etc/bank-queue/kiosk.conf` | The configuration file |
| `BQ_KIOSK_DATA` | `~/.local/share/ticket-reservation` | Folder of `state.json` (the last known state) |
| `BQ_KIOSK_CACHE` | `~/.cache/ticket-reservation/assets` | Asset cache |
| `BQ_SKIP_WIZARD` | (unset) | Go straight to the kiosk |
| `BQ_KIOSK_LANG` | (unset) | Start in this language (`ar`, `fr`, `en`) |
| `BQ_WINDOWED=1` | (unset) | A 1024×768 window instead of full screen, on a desktop |
| `QT_FORCE_STDERR_LOGGING=1` | (unset) | Send the log to the terminal; otherwise Qt may send it to journald |

### Headless hooks (with `QT_QPA_PLATFORM=offscreen`)

| Variable | What it does |
|---|---|
| `BQ_SCREENSHOT_START=<file.png>` | Saves the start (or closed) page once the state is read, then quits |
| `BQ_AUTO_SERVICE=<code>` + `BQ_SCREENSHOT=<file.png>` | Takes a ticket for this service (normal priority), saves the result or message page, then quits |
| `BQ_SCREENSHOT_IDLE=<file.png>` | Saves the idle screen once it shows, then quits |

[quickstart.md](../../specs/003-kiosk/quickstart.md) uses them for each layout and language.

## Manual checks on the hardware

These need the real machine and can't run in a test:

- **Touch mapping.** In the two-screen setup, a touch lands on the kiosk screen at the
  finger, not on the TV and not offset.
- **Printer.** Set `ticket.footer_text` to a French text with a typographic apostrophe
  (`à bientôt dans l’agence`) and take a ticket: the apostrophe prints, as do `é è à ç`.
  Unplug the printer and take a ticket: the screen says printing failed and asks the
  customer to note the number.
- **Restart.** Kill the app (`pkill ticket-reservation`): the screen manager starts it
  again and it shows the last state at once, even with the server stopped.
