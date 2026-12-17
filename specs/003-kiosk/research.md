# Research: Kiosk screen (003-kiosk)

Every decision below starts from what is already in `apps/ticket-reservation` on
`jiro-claude` (d691b93): `api_client`, `texts`, `ticket_printer` and `kiosk_window`, a Qt
Widgets screen.

## R1. How the Qt Quick screen fits into a Widgets app

- **Decision**: Keep `QApplication` and `main_window`. The setup wizard is still Widgets.
  When the wizard finishes, or is already done, `main_window` hands over to a new
  `kiosk_view` (a `QQuickView`, full screen on the primary screen) and hides itself.
  `kiosk_window.{h,cpp}` is deleted.
- **Rationale**:
  - The wizard needs no change.
  - A `QQuickView` renders directly. `QQuickWidget` would render off-screen and copy every
    frame, and it pulls in `libqt6quickwidgets6`.
  - The kiosk then has one window, and the screen manager matches it by process id as
    today.
- **Alternatives considered**:
  - `QQuickWidget` inside the stacked layout: an extra package and slower rendering.
  - Rewriting the wizard in QML: out of scope (FR-052).
  - A second binary: refused in the spec clarifications.

## R2. Where the screen logic lives (FR-060)

- **Decision**: A `kiosk_model` QObject in the `kiosk_core` static library holds all screen
  logic, and QML only draws what it exposes. That logic covers:
  - which page shows and when it changes;
  - the 8 s and 20 s confirmation timers;
  - the busy guard and the idle timer;
  - language and right-to-left;
  - template and idle-mode fallback;
  - theme values with their defaults;
  - the service rows;
  - the texts.

  `kiosk_model` gets the server state through `apply(live, status, online)`. It issues and
  prints through two injected functions (`issue_fn`, `print_fn`). Tests pass fakes for
  both; the app passes `api_client::issue_ticket` and `ticket_printer`.
- **Rationale**:
  - It can be tested on `offscreen` with plain QtTest, without a server or a printer, as
    Principle IV asks.
  - It follows the TV app's split between the `bqtv_core` library and its QML.
  - `api_client` stays unchanged except for the two additions in R5 and R6.
- **Alternatives considered**:
  - A state machine in QML (a `StackView` plus `Timer`s): it can't be unit-tested without
    QuickTest.
  - Keeping the logic in `kiosk_window`: it is tied to the Widgets code.

## R3. Product defaults and language names before the first connection

- **Decision**: Embed `contracts/settings.json` and `contracts/strings.json` as Qt
  resources, the way `tv-display/CMakeLists.txt` embeds `settings.json`. A new `catalog`
  module reads the defaults from them:
  - `texts::setting` and `texts::text` fall back to the catalog default when `/live` lacks a
    key, or when nothing has been read yet;
  - each language button's label is that language's own option label in `kiosk.languages`
    (`ar` → "العربية", `fr` → "Français", `en` → "English").

  jiro's hard-coded `names` map and the `#B00020` red go away; `theme.danger` replaces the
  red.
- **Rationale**:
  - The Go API already returns effective settings with defaults in `/live`
    (`settings.Effective`), but the kiosk needs them before its first `/live` read.
  - The defaults live in `contracts/`, as Principle VI requires.
  - The contract already has each language's name in that language, so no new text key is
    needed for it.
- **Alternatives considered**:
  - New `kiosk.language_*` text keys: a contract change for data the contract already has.
  - Copies of the defaults in C++: those would drift from the contract.

## R4. Images and fonts: disk cache verified by sha256 (FR-024)

- **Decision**: Add a new `asset_store` in `kiosk_core`.
  - It receives the wanted asset ids: `brand.logo`, `brand.logo_mono`, `brand.background`,
    `brand.font_latin`, `brand.font_arabic` and each service's `icon`.
  - It looks up each id's `sha256` in `/live.assets`, then downloads `GET
    /assets/{id}/file`, which the Go API serves publicly.
  - It verifies the sha256 and writes `<cache_dir>/<sha256>` through a `.part` file and an
    atomic rename. It emits `ready(sha)` when a file is ready.
  - Files in the cache that the state no longer references are deleted.
  - QML gets `file://` URLs.
  - Fonts are loaded with `QFontDatabase::addApplicationFont`, and the model exposes their
    family names.
  - `api_client::fetch_asset`, used today for the ticket logo, reads through
    `asset_store` too, so the printed logo also works offline.
- **Rationale**:
  - Images must survive a restart without the server (US4).
  - A file whose checksum doesn't match is never used (US2-7).
  - The TV app's `ad_cache` is built for large ad videos (Range resume, retained
    playlists), more than a few small images need.
- **Alternatives considered**:
  - Reusing `ad_cache`: it would mean moving TV code into a shared library in this epic.
  - Loading images straight from the server URL in QML: no offline, no checksum.

## R5. Saving the last state (US4, FR-040/041)

- **Decision**: `api_client` writes each good `/live` and status answer to
  `<data_dir>/state.json`. It writes a temporary file and then renames it.
  - `start()` first loads that file. If the file is valid, `api_client` sets `m_live` and
    `m_status` from it, stays offline, and emits `live_changed` and `status_changed`.
  - A file that is missing or doesn't parse is ignored.
  - `data_dir` is `QStandardPaths::AppDataLocation`, the folder that already holds the
    `wizard-done` flag. `cache_dir` is `CacheLocation`. Both can be overridden with the
    `BQ_KIOSK_DATA` and `BQ_KIOSK_CACHE` environment variables for tests.
- **Rationale**:
  - The saved state is exactly what the screen is drawn from. One file is enough.
  - Nothing changes in `kiosk.conf` or the installation (FR-053).
- **Alternatives considered**: a `[paths]` section in `kiosk.conf`. It isn't needed, since
  the default folders belong to the `kiosk` user already.

## R6. Bug: a failed `/live` read leaves the kiosk offline (FR-054)

- **Finding**: In `api_client::read_live`, an error or non-JSON answer calls
  `set_online(false)` and returns. While the event stream stays connected, nothing reads
  `/live` again until the next event. On a quiet branch that can take hours.
- **Decision**: On a failed read, start the reconnect timer with the same 1 s → 30 s
  backoff, aimed at `read_live` only. The first good read resets the backoff.
- **Test**: a small local HTTP fake in `tests/fake_server.h`, built on `QTcpServer`. It
  answers `/events` with a held-open stream and `/live` first with a 500, then with the
  fixture. The test checks that the kiosk comes back online without any event.

## R7. Bug: `’` prints as `?` (FR-055)

- **Finding**: `ticket_printer` selects code page WPC1252 (`ESC t 16`) but encodes with
  `QString::toLatin1()`. Latin-1 has no characters at 0x80–0x9F, where WPC1252 puts
  `’ ‘ “ ” € œ Œ … – —` and others, so they all print as `?`.
- **Decision**: Add a small `cp1252(QString)` encoder: Latin-1 below 0x80 and from 0xA0 to
  0xFF, plus the 27-entry table for 0x80–0x9F. Anything else becomes `?`.
- **Rationale**:
  - It is deterministic and easy to test.
  - `QStringEncoder` only supports windows-1252 when Qt is built with ICU, which ties the
    output to how Qt was built.
- **Test**: a new case in `tst_ticket_printer` checks that `’`, `€` and `œ` give 0x92, 0x80
  and 0x9C.

## R8. Times shown follow the server's clock (FR-035)

- **Finding**: `kiosk_window::next_opening` takes the weekday from `QDate::currentDate()`,
  which is the kiosk's own clock.
- **Decision**: `kiosk_model` takes the day and time from the branch status `local_time`,
  falling back to `/live.server_time`, and never from the local clock.

## R9. Ticket confirmation and the texts it needs

- **Decision**: The confirmation timing is 8 s after a successful print and 20 s after a
  print failure, with an "OK" button in both cases. It uses these texts:

  | When | Key | Status |
  |------|-----|--------|
  | Heading | `kiosk.your_number` | exists |
  | Printed | `kiosk.take_ticket` | exists |
  | Print failed | `kiosk.printer_error` | exists |
  | Print failed, second line | `kiosk.note_number` (fr "Notez votre numéro", en "Please note your number", ar "يرجى تدوين رقمك") | **new** |
  | Button | `kiosk.ok` (fr "OK", en "OK", ar "حسناً") | **new** |

  The two new keys go into `contracts/strings.json` with audience `kiosk`, in their own
  commit, and jiro has to agree before code relies on them (Principle I). The Go API checks
  texts against `strings.json`, so it picks the keys up from the shared contract.
- **Alternatives considered**: putting the whole sentence in the existing
  `kiosk.printer_error`. That changes the meaning of a text banks may already have edited.

## R10. Polling the branch status every minute (Principle III)

- **Finding**: jiro's `api_client` reads `GET /branches/{id}/status` every 60 s, because
  opening hours change with time and no event announces it. Principle III forbids polling
  on a timer.
- **Decision**: Keep it in this epic and record it under Complexity Tracking. The
  alternative is to work out open or closed on the kiosk from `hours.*` and the server
  clock. That would duplicate the Go API's rules (holidays, `last_ticket_minutes_before_
  close`, `enforce`) in a second place. The real fix is a server-side event at opening and
  closing time, which is for jiro's Go API.

## R11. Templates and the admin preview (SC-004)

- **Decision**: The QML copies the layout rules of
  `admin/src/lib/preview/KioskPreview.svelte`:
  - grid: 2 columns, 3 when there are more than 6 services;
  - list: one row per service;
  - large buttons: one tall button per row;
  - a header bar in `theme.primary` with the logo and brand name, then the welcome text and
    "choose service".

  The background image covers the screen. An unknown template means `grid`; an unknown
  idle mode means `logo`.

  Overflow differs between the two. The preview scales down; the kiosk scrolls vertically
  (a `Flickable`) once the buttons reach their minimum touch height of 96 px, so no service
  is hidden.

## R12. Packages

- **Build**: the build container (`qt-build/Containerfile`) already has
  `qt6-declarative-dev` and its tools. The executable adds `Qt6::Quick` and `Qt6::Qml`.
- **Runtime**: `build-qt-apps.sh` lists the shared libraries with `ldd`, so `libqt6quick6`
  and `libqt6qml6` are picked up on their own. The QML modules used (`QtQuick`,
  `QtQuick.Layouts`, `QtQuick.Window`) are already in `QT_PKGS` in `build-iso.sh`.
  Nothing new to add.
