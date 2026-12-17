# Quickstart: validate the kiosk screen

## Prerequisites

- Qt 6.8 with `qt6-base-dev` and `qt6-declarative-dev`, CMake ≥ 3.16. Or the build container
  used by `build-qt-apps.sh`.
- For the end-to-end runs: Docker, and `dev/go-api.sh up`, which starts the Go API and
  PostgreSQL on `:8080` with login `admin`/`demo` (`super`/`demo` for logo, background and font uploads).

## Build and unit tests (no server, no screen)

```bash
cmake -S apps/ticket-reservation -B apps/ticket-reservation/build
cmake --build apps/ticket-reservation/build -j
QT_QPA_PLATFORM=offscreen ctest --test-dir apps/ticket-reservation/build --output-on-failure
```

Expected: every test passes, the earlier ones and these new ones:

- `tst_kiosk_model`: the page flow, the 8 s and 20 s confirmation, the busy guard, idle,
  the language reset, template and idle fallback, theme defaults, the service rows, and the
  refusal texts.
- `tst_asset_store`: verify, reject a bad sha256, survive a restart, clean-up.
- `tst_api_client`: the saved state is loaded without a server, and a failed `/live` read
  is retried (FR-054), against the local fake server.
- `tst_ticket_printer`: `’ € œ` give 0x92, 0x80 and 0x9C (FR-055).
- `tst_qml_pages`: `Main.qml` loads with no QML warnings for each template and page, in
  `fr` and `ar`.

`tst_api_client` also runs its live-API cases when `BQ_API_URL=http://127.0.0.1:8080` is
set.

## Screenshots per template and language

```bash
dev/go-api.sh up
export BQ_KIOSK_CONFIG=$PWD/scratch-kiosk.conf BQ_SKIP_WIZARD=1   # server=http://127.0.0.1:8080, printer=/tmp/ticket.bin
for tpl in grid list largeButtons; do
  # set kiosk.template=$tpl in the admin (Kiosk page), or PATCH /settings with the admin token
  for lang in fr ar; do
    BQ_KIOSK_LANG=$lang BQ_SCREENSHOT_START=/tmp/kiosk-$tpl-$lang.png \
      QT_QPA_PLATFORM=offscreen apps/ticket-reservation/build/ticket-reservation
  done
done
```

Expected:
- Each picture matches the admin's kiosk preview for the same settings: layout, colours,
  logo and order.
- The `ar` pictures are mirrored and use the bank's Arabic font.

## Take a ticket end to end

```bash
BQ_AUTO_SERVICE=A BQ_SCREENSHOT=/tmp/kiosk-result.png \
  QT_QPA_PLATFORM=offscreen apps/ticket-reservation/build/ticket-reservation
```

Expected:
- The picture shows the issued number.
- The number appears in the admin's queue view.
- `/tmp/ticket.bin` holds the ESC/POS bytes.
- With `printer=/nonexistent`, the picture shows the printer error and "note your number"
  instead.

## Offline and restart (US4)

1. Run the kiosk on screen against the API, then `dev/go-api.sh down`. Within 45 s the
   offline marker shows and the services stay.
2. Tap a service. The offline text shows, and no ticket appears after the API is back.
3. Quit the kiosk and start it again with the API still down. The last services, logo and
   colours show at once, with the marker.
4. `dev/go-api.sh up`. Within 30 s the marker is gone.

## Closed, refusals and idle (US5)

Set `kiosk.idle_timeout_sec` to 10 (its minimum) to wait less.

```bash
BQ_SCREENSHOT_IDLE=/tmp/kiosk-idle.png \
  QT_QPA_PLATFORM=offscreen apps/ticket-reservation/build/ticket-reservation
```

- The picture shows the idle screen in the `kiosk.idle_screen` mode, in the bank's default
  language: in `logo` mode, the logo, the bank's name, the welcome text and the language
  buttons; in `background` mode, the welcome text over the background. A touch shows the
  services again.
- With `hours.enforce` on and today without hours, `BQ_SCREENSHOT_START` shows the closed
  page with the next opening time.
- With `numbering.max_per_day` at 1 and one ticket already issued, `BQ_AUTO_SERVICE` gives
  the daily-limit text.

## Bug FR-054 by hand

Stop only PostgreSQL while the API keeps running, so `/live` returns 500 while `/events`
stays up. Restart PostgreSQL. The kiosk comes back online within 30 s without any event.

## Hardware (manual, listed in `apps/ticket-reservation/README.md`)

- Touches land on the kiosk screen in a two-screen setup (touch mapping).
- A printed ticket with a French `’` in `ticket.footer_text` prints the apostrophe.
