---
description: "Tasks for 003-kiosk: the Qt Quick kiosk screen inside apps/ticket-reservation"
---

# Tasks: Kiosk screen ("Take a ticket")

**Input**: Design documents from `specs/003-kiosk/`: plan.md, spec.md, research.md,
data-model.md, contracts/kiosk-ui.md, quickstart.md.

**Tests**: Included. Constitution IV requires automated tests for state and protocol logic,
and the plan lists the test files. Every test runs on `QT_QPA_PLATFORM=offscreen` through
ctest.

**Organization**: One phase per user story from spec.md, in the spec's order. Each story ends
with green tests, its Independent Test, and one commit. Pushing waits until GitHub login works
again.

**Paths**:
- `app/` is short for `apps/ticket-reservation/`.
- The research decisions are cited as R1–R12 (research.md).
- The data model is cited as `data-model.md` and its section.

**Naming**: snake_case for C++ names, files and JSON keys. QML type names are `Upper_snake`
(QML forces the capital letter). Notify signals are `<prop>Changed`.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: can run in parallel (different files, no unfinished dependencies)
- **[Story]**: the user story from spec.md (US1–US6)

---

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: The contract texts, the build and the test scaffolding.

- [X] T001 Add `kiosk.note_number` and `kiosk.ok` to `contracts/strings.json`:
  - audience `["kiosk"]`, with the max lengths and fr/en/ar defaults from
    `specs/003-kiosk/contracts/kiosk-ui.md` §1;
  - commit this alone ("Add the kiosk's OK and note-your-number texts");
  - flag it for jiro's agreement in the commit body (Principle I).
- [X] T002 Update `app/CMakeLists.txt`:
  - find `Qt6::Quick` and `Qt6::Qml` for the executable;
  - add `qt_add_resources(kiosk_core "contracts" PREFIX /contracts BASE ../../contracts FILES ../../contracts/settings.json ../../contracts/strings.json)`, as `tv-display/CMakeLists.txt` does;
  - add `qt_add_qml_module(ticket-reservation URI BankQueue.Kiosk QML_FILES qml/*.qml)`;
  - add the new `kiosk_core` sources (`catalog`, `asset_store`, `kiosk_model`) and the
    executable source `kiosk_view`;
  - add the new tests `tst_kiosk_model`, `tst_asset_store` and `tst_qml_pages` to the
    existing test loop (`tst_qml_pages` also links `Qt6::Quick`);
  - remove `kiosk_window` from the sources.
- [X] T003 [P] Add `apps/ticket-reservation/build/` to `.gitignore`.
- [X] T004 [P] Extend `app/tests/fixtures.h` with `kiosk_live_fixture()`:
  - three services, one of them inactive, with `sort_order` out of order, a `color`, and an
    `icon` asset id;
  - `queues` for each service;
  - two `priority_categories`;
  - settings `kiosk.template`, `kiosk.languages` = `["ar","fr","en"]`,
    `kiosk.default_language`, `kiosk.welcome_text`, `kiosk.idle_*`, `kiosk.show_*`,
    `brand.*` and some `theme.*`;
  - `texts` that lack one key in `ar`;
  - an `assets[]` entry with a sha256;
  - add `status_fixture(open)` and `ticket_fixture()` (string `number` "A045",
    `position` 5, `estimated_wait_sec` 600).
- [X] T005 [P] Create `app/tests/fake_server.h`: a `QTcpServer` HTTP fake (R6) whose
  per-path answers the tests can program:
  - status, body and delay per path;
  - `/events` held open, with a method that sends an event line;
  - a counter of requests per path.

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: The catalog defaults, the model skeleton and the QML window that every story
builds on.

**⚠️ No story work starts before this phase is done.**

- [X] T006 Implement `app/src/catalog.{h,cpp}` (R3):
  - load the defaults from the `:/contracts/settings.json` and `:/contracts/strings.json`
    resources: `setting_default(key)`, `text_default(key, lang)`;
  - `language_label(code)` gives the `kiosk.languages` option label in that language
    itself.
- [X] T007 Extend `app/src/texts.{h,cpp}`:
  - `setting()` falls back to `catalog::setting_default` when `/live` lacks the key;
  - `text()` falls back: requested language → `kiosk.default_language` →
    `catalog::text_default` → key (FR-014).

  This replaces the current fallback to French. Keep the existing signatures.
- [X] T008 [P] Extend `app/tests/tst_texts.cpp`:
  - defaults when `/live` is empty;
  - the fallback order of `text()`;
  - `language_label("ar") == "العربية"`.
- [X] T009 Create `app/src/kiosk_model.{h,cpp}` (R2), a skeleton QObject in `kiosk_core`:
  - the properties and invokables from `data-model.md` "Screen model";
  - `apply(live, status, online)`;
  - the injected `issue_fn` and `print_fn` (`std::function`);
  - a `set_durations()` test hook for the 8 s, 20 s, 5 s, 10 s and idle times;
  - `t(key, vars)` through `texts::text`, which bumps `texts_revision`;
  - `lang`, `rtl` and `online` working. The pages come in US1.
- [X] T010 Create `app/src/kiosk_view.{h,cpp}` (R1), in the executable:
  - a `QQuickView` that sets the context property `kiosk` and loads
    `qrc:/qt/qml/BankQueue/Kiosk/qml/Main.qml`;
  - it goes full screen on the primary screen and follows `primaryScreenChanged`, as
    `main_window::place_on_primary_screen` does;
  - it owns `api_client` and wires `live_changed`, `status_changed` and `online_changed`
    into `kiosk_model::apply`;
  - `issue_fn` calls `api_client::issue_ticket`, and `print_fn` calls
    `ticket_printer::build`/`send` (the logo via `fetch_asset`).
- [X] T011 Change `app/src/main_window.cpp`:
  - `show_kiosk()` creates a `kiosk_view`, shows it, and hides and closes the Widgets window;
  - drop the `kiosk_window` include;
  - delete `app/src/kiosk_window.{h,cpp}`.
- [X] T012 Create `app/qml/Main.qml` as a shell:
  - a root `Item` with `LayoutMirroring.enabled: kiosk.rtl` and
    `LayoutMirroring.childrenInherit: true`;
  - the background colour from `kiosk.theme.background`;
  - a `Loader` that picks the page by `kiosk.page`;
  - a full-screen `MouseArea`/`TapHandler` (pass-through) that calls `kiosk.touched()`.

**Checkpoint**: the app builds; after the wizard it opens the QML window; `tst_texts` passes.

---

## Phase 3: User Story 1 - Take a ticket (Priority: P1) 🎯 MVP

**Goal**: Everything jiro's screen did, now on the Qt Quick screen in the default look with
the grid template. The confirmation shows for 8 s after a print, or 20 s after a print
failure, with an "OK" button.

**Independent Test**: spec.md US1. Start the Go API with two services; tap a service; the
number shown is the issued one, it shows in the queue, and the kiosk returns to the start
after 8 s (20 s with the printer unplugged).

### Tests for User Story 1

- [X] T013 [P] [US1] Write `app/tests/tst_kiosk_model.cpp` cases for the page flow, using the
  fake `issue_fn`/`print_fn` and short durations:
  - active services sorted by `sort_order` (FR-001);
  - service → `working` → `result` without categories; service → `category` with them;
  - "normal" is first, with id 0;
  - `back()` returns to the start;
  - `result` lasts 8 s when printed and 20 s when not, and `ok()` closes it early (FR-004);
  - a second tap while `working` is ignored, and a late answer is dropped (FR-005);
  - each `meta` line follows `kiosk.show_waiting_count` and `kiosk.show_estimated_wait`
    (FR-006), and `ticket_meta` shows `position - 1` (data-model.md "Rules carried from the
    spec").
- [X] T014 [P] [US1] Add a `tst_qml_pages.cpp` test that loads `Main.qml` in a
  `QQuickView` with a `kiosk_model` fed by the fixture, sets each page in turn, and fails on
  any QML warning (`QTest::failOnWarning`).

### Implementation for User Story 1

- [X] T015 [US1] Implement the pages in `app/src/kiosk_model.cpp` (data-model.md "Pages"):
  - `choose_service`, `choose_category`, `back`, `ok`;
  - the busy guard;
  - the result timers (8 s / 20 s), using `print_fn`'s bool for `printed`;
  - the `services` rows with their `meta` text;
  - the `categories` list;
  - the `ticket_*` fields;
  - every return to the start resets `lang`.
- [X] T016 [P] [US1] Create `app/qml/Start_page.qml` and `app/qml/Service_button.qml`:
  - the welcome text, then `kiosk.choose_service`, then the services in a `GridLayout`
    (2 columns, 3 above 6 services);
  - each button shows `name` and `meta` and calls `kiosk.choose_service(id)`.
- [X] T017 [P] [US1] Create `app/qml/Category_page.qml`: the service name as title, one
  button per `kiosk.categories` entry, and a `kiosk.back` button.
- [X] T018 [P] [US1] Create `app/qml/Working_overlay.qml`: a dimmed overlay with a busy
  indicator that blocks input while `kiosk.page === "working"`.
- [X] T019 [P] [US1] Create `app/qml/Result_page.qml`:
  - `kiosk.your_number`, the large `ticket_number`, `ticket_service` and `ticket_meta`;
  - then `kiosk.take_ticket` when printed, or `kiosk.printer_error` and `kiosk.note_number`
    when not;
  - a `kiosk.ok` button.
- [X] T020 [P] [US1] Create `app/qml/Message_page.qml`: the `message_text` in large type.
- [X] T021 [US1] Port the headless hooks to `app/src/kiosk_view.cpp`
  (contracts/kiosk-ui.md §3):
  - `BQ_SCREENSHOT_START`, `BQ_AUTO_SERVICE`, which picks "normal" on the category page, and
    `BQ_SCREENSHOT`, using `grabWindow()`;
  - the new `BQ_KIOSK_LANG`.
- [X] T022 [US1] Run the US1 Independent Test against `dev/go-api.sh up` with
  `BQ_AUTO_SERVICE` and `printer=/tmp/ticket.bin`, then `printer=/nonexistent`. Then commit
  US1.

**Checkpoint**: the MVP. The new screen issues and prints tickets like jiro's did.

**Notes from implementation**:
- QML reads texts from a `tx` map property (every `kiosk.*` text already in the current
  language) instead of `t()` plus `texts_revision`. Bindings then update without a revision
  counter.
- To match jiro's screen (FR-003), US1 already has the language buttons, labelled from the
  catalog, and a `Closed_page.qml` with the next opening time. T025 and T045 only refine them.
- The QML lives in a static module, `kiosk_qml`, that the app and `tst_qml_pages` both link.
  The project now requires Qt 6.8, since `loadFromModule` needs 6.7 or later.
- Checked on 2026-12-10 against `dev/go-api.sh up HEAD`:
  - start page in fr and ar, then result A002 printed;
  - with `printer=/nonexistent`: C001 with the printer error and "note your number";
  - both tickets in the queue;
  - all 5 test programs pass, including jiro's live-API cases (`BQ_API_URL`).

---

## Phase 4: User Story 2 - Language (Priority: P2)

**Goal**: The language choice in the bank's order, labelled from the catalog. Every text
follows the chosen language with fallbacks; Arabic is mirrored and uses the Arabic font; the
language resets at the start.

**Independent Test**: spec.md US2. Set ar, fr, en with fr as default; check every page in
each language, and that Arabic is mirrored.

- [X] T023 [P] [US2] Add `tst_kiosk_model` cases:
  - `languages` is empty with one language, and in the bank's order with more;
  - a default language not among those offered gives the first offered one;
  - `choose_language` updates `rtl` and bumps `texts_revision`;
  - the language resets after the result, the message, and the idle timeout (FR-013);
  - service and category names follow `lang` (FR-007).
- [X] T024 [US2] Implement `languages` in `app/src/kiosk_model.cpp` from `kiosk.languages`
  with `catalog::language_label`, plus `choose_language()` and the default-language rule.
- [X] T025 [P] [US2] Create `app/qml/Language_bar.qml`: one button per `kiosk.languages`
  entry, the current one highlighted, each label in its own language. Place it on
  `Start_page.qml`.
- [X] T026 [US2] Make every `Text` in `app/qml/*.qml` re-read `kiosk.t()` when
  `kiosk.texts_revision` changes. Check that no layout uses explicit left/right anchors that
  would ignore `LayoutMirroring`.
- [X] T027 [US2] Take `BQ_KIOSK_LANG=ar` and `fr` screenshots (quickstart "Screenshots"),
  check the US2 Independent Test, and commit US2.

**Notes from implementation**:
- `choose_language` ignores a language the bank doesn't offer, and does nothing on the
  working, result and category pages.
- The language choice also shows on the closed page, as on jiro's screen.
- The bank's own Arabic and Latin fonts come with the assets in US3 (T032). Until then the
  system fonts are used (`fonts-noto-core`).
- Checked on 2026-12-10 against `dev/go-api.sh up HEAD` with `kiosk.languages` set to
  ar, fr, en:
  - the start page in each language, with Arabic mirrored;
  - an Arabic result page, whose "حسناً" comes from the embedded contract because the Go
    API does not send `kiosk.ok` yet.

---

## Phase 5: User Story 3 - Branding and templates (Priority: P3)

**Goal**: The bank's theme, brand name, logo, background, fonts, welcome text, service
colours and icons, and the grid, list and large-buttons templates, all matching the admin
preview. Assets are cached on disk and verified by sha256.

**Independent Test**: spec.md US3. Change the template, colours, logo and welcome text in the
admin; the kiosk follows within 5 s and matches the admin preview.

### Tests for User Story 3

- [X] T028 [P] [US3] Write `app/tests/tst_asset_store.cpp` with `fake_server.h`:
  - a download is verified and saved as `<sha256>`;
  - a sha256 mismatch is rejected, leaves no file and is retried;
  - a cached file is not downloaded again after a new `asset_store` is created on the same
    folder;
  - unreferenced files are deleted;
  - `BQ_KIOSK_CACHE` is honoured.

  See data-model.md "Asset cache".
- [X] T029 [P] [US3] Add `tst_kiosk_model` cases:
  - `template_name` falls back to `grid` for an unknown value;
  - every `theme` key falls back to the contract default when unset;
  - `brand_name` and `welcome_text` follow `lang`;
  - `logo_url`, `background_url` and the service `icon_url` are empty until the asset is
    ready, then `file://` URLs.

### Implementation for User Story 3

- [X] T030 [US3] Implement `app/src/asset_store.{h,cpp}` (R4):
  - `want(ids, live_assets)`;
  - downloads of `/assets/{id}/file` through `.part` files with an atomic rename;
  - sha256 verification;
  - retries with 1 s → 30 s backoff;
  - `path_for(sha)`, a `ready(sha)` signal, and `retain(set)`.
- [X] T031 [US3] Route `api_client::fetch_asset` in `app/src/api_client.cpp` through
  `asset_store`, so the printed logo also comes from the disk cache. Drop the in-memory
  `m_asset_cache`.
- [X] T032 [US3] Implement the branding in `app/src/kiosk_model.cpp`:
  - `theme`, `brand_name`, `welcome_text`, `template_name`;
  - `logo_url` (`brand.logo`, or else `brand.logo_mono`), `background_url` and the service
    `icon_url`, driven by `asset_store::ready`;
  - `font_latin` and `font_arabic` from `QFontDatabase::addApplicationFont`, loaded in
    `kiosk_view`.
- [X] T033 [P] [US3] Create `app/qml/Header_bar.qml`: a `theme.primary` bar with the logo and
  `brand_name` in `theme.text_on_primary`.
- [X] T034 [US3] Apply the templates in `app/qml/Start_page.qml` and
  `app/qml/Service_button.qml` (R11):
  - grid, list, or large buttons;
  - the button colour is the service `color`, or else `theme.primary`, with its icon;
  - a `Flickable` scrolls once the buttons reach their 96 px minimum;
  - long names wrap with an ellipsis.
- [X] T035 [US3] Apply the theme in `app/qml/Main.qml` and on every page:
  - `background_url` covers the screen;
  - text uses `theme.text`;
  - the font family is `font_arabic` when `rtl`, otherwise `font_latin`, falling back to
    the default font when empty;
  - no colour or font literal is left in `app/qml/` (grep check).
- [X] T036 [US3] Take screenshots for each template in `fr` and `ar`, compare them with the
  admin's Kiosk preview (SC-004), check the US3 Independent Test, and commit US3.

**Notes from implementation**:
- `asset_store` belongs to `api_client`, which serves the printed ticket's logo from the disk
  cache as well.
- `kiosk_model::wanted_assets()` lists the logo, the mono logo, the background, both fonts,
  the ticket logo and the icons of the active services.
- The view loads each font file once with `QFontDatabase` and passes its family to the model.
  In Arabic without a bank Arabic font, the Latin font is used and Qt takes the Arabic glyphs
  from a system font.
- In the list and large-button templates the service icon sits beside the name, so the short
  rows don't clip it. In the grid it sits above the name.
- The language choice moved below the services, as in the admin preview. A header bar with
  the logo and bank name tops the start and closed pages.
- Checked on 2026-12-10 against `dev/go-api.sh up HEAD` (account `super`/`demo`):
  - uploaded a logo, a background, an icon, NotoSerif (Latin) and NotoKufiArabic (Arabic),
    set the theme and the bank name, and switched the template;
  - the five files were verified into the cache;
  - screenshots of grid, list and large buttons in fr and ar match the admin preview's
    layout and use both fonts;
  - the dev API was reset afterwards.

---

## Phase 6: User Story 4 - Live state and offline (Priority: P4)

**Goal**:
- The offline marker shows, and a tap while offline shows the offline text.
- The last state survives a restart.
- Times follow the server's clock.
- Bug FR-054: a failed `/live` read is retried.

**Independent Test**: spec.md US4. Stop the server while the kiosk runs, restart the kiosk
with the server down, then start the server again.

- [X] T037 [P] [US4] Add `app/tests/tst_api_client.cpp` cases with `fake_server.h`. They run
  without `BQ_API_URL`:
  - with a saved `state.json` and the server down, `start()` emits `live_changed` with the
    saved state and `online()` is false (FR-040);
  - a corrupt or `version != 1` file is ignored (FR-041);
  - a good read rewrites the file;
  - `/live` answers 500 once while `/events` stays open, and `api_client` is back online
    with no event sent (FR-054).
- [X] T038 [P] [US4] Add `tst_kiosk_model` cases:
  - a service tap while offline gives `message` with `kiosk.offline` and does not call
    `issue_fn` (FR-034);
  - `opens_at_text` uses the status `local_time` and `/live.server_time`, never the local
    clock (R8).
- [X] T039 [US4] Implement the saved state in `app/src/api_client.{h,cpp}` (R5,
  data-model.md "Saved state"):
  - load it in `start()`;
  - save it after each good `/live` and status read, through a temporary file and a rename;
  - honour `BQ_KIOSK_DATA`.
- [X] T040 [US4] Fix FR-054 in `app/src/api_client.cpp` (R6): a failed `read_live` sets
  offline and schedules another `read_live` with the 1 s → 30 s backoff; a good read resets
  the backoff.
- [X] T041 [P] [US4] Create `app/qml/Offline_marker.qml`: a small marker in a corner in
  `theme.danger`, with the `kiosk.offline` text, shown while `!kiosk.online`. Place it in
  `Main.qml`.
- [X] T042 [US4] Run the US4 Independent Test (quickstart "Offline and restart" and "Bug
  FR-054 by hand"), then commit US4.

**Notes from implementation**:
- `state.json` holds `{version: 1, saved_at, live, status}`. It is written as `.tmp` and then
  renamed after each good `/live` or status read, and loaded in `start()` before connecting.
  `set_data_dir()` and `BQ_KIOSK_DATA` move it for tests.
- `tst_api_client`'s fake-server cases now always run. Only jiro's two live-API cases still
  need `BQ_API_URL`, and the whole file keeps its state and cache in a temporary folder.
- The offline marker is a strip across the top that pushes the page down, so it never covers
  anything.
- The view always gives QML a real font family: the bank's, else the system default.
  `font.family: ""` had made QML pick a monospaced font.
- The kiosk logs `kiosk: online` and `kiosk: offline (…)`. Qt sends logs to the journal when
  stderr is not a terminal, so use `QT_FORCE_STDERR_LOGGING=1` to see them in a pipe
  (README, T052).
- Checked on 2026-12-10 against `dev/go-api.sh up HEAD`:
  - a connected run saved `state.json`;
  - with the API container stopped, a restart showed the last services with the marker;
  - after the API started again, the kiosk was online 3 s later.

  Stopping only PostgreSQL does not reproduce FR-054 by hand: `/live` then hangs rather than
  failing, and without an event nothing reads it. The fake-server test reproduces it exactly.

---

## Phase 7: User Story 5 - Closed, errors and idle (Priority: P5)

**Goal**: The closed page with the next opening time; a distinct text for each refusal; the
10 s no-answer case; the idle page in the bank's mode, with a touch to wake.

**Independent Test**: spec.md US5. Close the hours, set the daily limit to 1, disable a
service between screen and tap, and leave the kiosk untouched in each idle mode.

- [X] T043 [P] [US5] Add `tst_kiosk_model` cases:
  - the `closed` page while `status.open == false`, and back to `start` when it opens;
  - each refusal code maps to its text (data-model.md "Rules carried from the spec");
  - no answer within 10 s gives `kiosk.service_unavailable`;
  - the idle timeout gives `idle`, or stays on `start` when the mode is `services`;
  - `touched()` on `idle` goes to `start` without issuing;
  - an unknown `idle_mode` gives `logo`;
  - no active service gives the `kiosk.service_unavailable` text.
- [X] T044 [US5] Implement the closed page, the refusal map, the 10 s request timeout, and
  the idle timer and idle page in `app/src/kiosk_model.cpp`:
  - the idle timer restarts on `touched()`;
  - it is paused while `working` or `result`.
- [X] T045 [P] [US5] Create `app/qml/Closed_page.qml`: `closed_text` and `opens_at_text`,
  under the header.
- [X] T046 [P] [US5] Create `app/qml/Idle_page.qml`:
  - `logo` mode: a large logo, `brand_name` and `welcome_text`, with the language choice
    when there is more than one language;
  - `background` mode: the background image with `welcome_text`.
- [X] T047 [US5] Run the US5 Independent Test against the Go API, then commit US5.

**Notes from implementation**:
- The closed page, the refusal map, the 10 s timeout and the "no active service" text came
  with US1 (see its notes) and were already tested. US5 added the idle part and the tests
  for it.
- Going idle first returns to the start in the bank's default language, so the next
  customer never meets the last one's language. A touch, or a language button on the idle
  screen, wakes the kiosk; the language button also sets that language. Neither issues a
  ticket.
- The idle timer waits while a ticket is under way (`working`, `result`). The closed page
  rests too, and wakes back to `closed`. `services` mode never leaves the start page, and
  an unknown mode is `logo`. `kiosk.idle_timeout_sec` is at least 10 s.
- `background` mode draws only the welcome text, because `Main.qml` already shows the
  background image behind every page.
- New headless hook: `BQ_SCREENSHOT_IDLE=<file.png>` saves the idle screen once it shows.
- Checked against the Go API with a 10 s timeout, a test logo and background, and the
  brand name. Pictures: logo mode in fr and ar (mirrored), background mode, the closed
  page ("Ouverture à 08:00") with `hours.enforce` on and today without hours, the idle
  screen while closed, and the daily-limit refusal (`numbering.max_per_day` 1). The dev
  API settings were put back and the test assets deleted.
- `/live` from the Go API has no `closed` or `opens_at`. The kiosk takes them from the
  status read, as planned.

---

## Phase 8: User Story 6 - Deployment (Priority: P6)

**Goal**: The installed machine runs the new screen and the wizard still works. Bug FR-055:
characters in CP1252 print correctly.

**Independent Test**: spec.md US6. Build the ISO, install it in a two-screen VM, reboot, and
check that the new screen is on the kiosk screen.

- [X] T048 [P] [US6] Add a `app/tests/tst_ticket_printer.cpp` case: `’`, `€` and `œ` encode
  to 0x92, 0x80 and 0x9C, and Arabic or other text outside CP1252 encodes to `?` (FR-055).
- [X] T049 [US6] Fix FR-055 in `app/src/ticket_printer.cpp` (R7): replace `latin1()` with a
  `cp1252()` encoder (Latin-1 plus the 0x80–0x9F table).
- [X] T050 [US6] Run `./build-qt-apps.sh` and check:
  - every ctest passes in the container;
  - `ticket-reservation` links `libqt6quick6`;
  - `runtime-packages.txt` lists the Quick and Qml libraries.

  Then check that `QT_PKGS` in `build-iso.sh` covers `QtQuick`, `QtQuick.Layouts` and
  `QtQuick.Window` (R12). Expected: no change; add packages only if something is missing.
- [ ] T051 [US6] Install the ISO in a VM with two screens and run the US6 Independent Test:
  - the wizard on first boot;
  - then the new screen on the kiosk output;
  - a crash restarted by the screen manager;
  - the fallback with a single screen and no screen manager.

  Then commit US6.

**Notes from implementation**:
- FR-055: `ticket_printer::cp1252()` replaces `toLatin1()`. It reads code points, so an
  emoji is one `?`, not two, and the 0x80-0x9F holes (0x81, 0x8D, 0x8F, 0x90, 0x9D) take
  nothing. The QR content stays UTF-8, as QR byte mode wants. Against the dev API, the
  service "Retrait d’espèces" now prints `d\x92esp\xe8ces`; before, the `’` was a `?`.
- T050 ran with Docker in place of podman, through a `podman` shim (`exec docker "$@"`) on
  the PATH; the script itself is unchanged. In the Debian 13.8 container (Qt 6.8.2), the
  6 kiosk suites and the 8 TV suites pass. `ticket-reservation` needs `libQt6Quick` and
  `libQt6Qml`, and `runtime-packages.txt` lists `libqt6quick6`, `libqt6qml6`,
  `libqt6qmlmodels6` and `libqt6qmlworkerscript6`. The kiosk QML imports only `QtQuick`
  and `QtQuick.Layouts`, which `QT_PKGS` covers, so `build-iso.sh` needs no change.
- Extra check in place of the VM: a plain `debian:13.8` container with only `QT_PKGS`
  and `runtime-packages.txt` installed runs the built binary against the dev API. The
  start page shows in fr and ar (mirrored), and a ticket is issued and printed, with no
  missing QML module.
- Deployment needs no change: `cage@.service` and `scripts/main.sh` still start
  `/usr/local/bin/ticket-reservation`, which now shows the Qt Quick screen.
- T051 is still open: this machine has no QEMU and no xorriso, so the ISO can't be built
  and installed in a VM here. It needs a machine with both, or the branch hardware.

---

## Phase 9: Polish & Cross-Cutting Concerns

- [X] T052 [P] Write `apps/ticket-reservation/README.md`:
  - build and offscreen tests;
  - `kiosk.conf`;
  - the environment variables from contracts/kiosk-ui.md §3;
  - the headless hooks;
  - the manual hardware checks: touch mapping, and the real printer with `’` (Principle IV).
- [X] T053 [P] Check client-agnosticism (FR-022, SC-007): grep `app/src` and `app/qml` for
  colour literals (`#[0-9A-Fa-f]{3,8}`), quoted customer-facing words and language names.
  Each hit must be a catalog lookup or a test.
- [X] T054 Add the kiosk tests to `dev/check-all.sh` (a `kiosk` part running the build and
  `ctest`), and add a kiosk line to the table in `dev/README.md`.
- [X] T055 Run every quickstart.md section end to end, tick `TODO` items that are now done,
  and update `checklists/requirements.md` if anything changed.

**Notes from implementation**:
- T053: the only hits are comments, and `"transparent"` in `Working_overlay.qml` (no
  colour of the bank's). Every customer-facing word, including the ticket's lines, comes
  from the catalog or the server.
- T054: `dev/check-all.sh kiosk` builds (Release) and runs the 6 suites; the default run
  now has four parts.
- T055, on the final build against the Go API: the three layouts in fr and ar, a ticket
  end to end (205 bytes printed), the printer failure with "note your number", and the
  idle screen, all with no QML warning. Offline and restart were checked in US4; FR-054 by
  hand can't be reproduced (`/live` hangs rather than fails with PostgreSQL stopped), and
  its test covers it. The spec did not change, so `checklists/requirements.md` stays as
  is. The hardware checks and the VM install (T051) are open items in `TODO`.

---

## Dependencies & Execution Order

### Phases

- **Setup (T001–T005)**: no dependencies. T001 is committed alone and goes to jiro early.
- **Foundational (T006–T012)**: needs Setup. Blocks every story.
- **US1 (T013–T022)**: needs Foundational. This is the MVP.
- **US2 (T023–T027)**: needs US1, for the pages that show the texts.
- **US3 (T028–T036)**: needs US1. It can run alongside US2, except that both edit
  `Start_page.qml` (merge with care).
- **US4 (T037–T042)**: needs Foundational for `api_client` and US1 for the offline tap. It
  doesn't depend on US2 or US3.
- **US5 (T043–T047)**: needs US1. Its idle page uses US3's logo and background when present.
- **US6 (T048–T051)**: T048 and T049 can start any time after Setup. T050 and T051 need US1
  through US5.
- **Polish (T052–T055)**: last.

### Within each story

Tests first, written to fail, then the model, then the QML, then the Independent Test and the
commit.

### Parallel opportunities

- **Setup**: T003, T004 and T005.
- **Foundational**: T008 with T009–T012.
- **US1**: T013 and T014; then the QML pages T016–T020 together once T015 is done.
- **US3**: T028 and T029; and T033 with T030–T032.
- **US4**: T037, T038 and T041.
- **US5**: T045 and T046.
- **US6**: T048 any time.

## Parallel Example: User Story 1

```text
# After T015 (model pages), the QML pages are independent files:
T016 Start_page.qml + Service_button.qml
T017 Category_page.qml
T018 Working_overlay.qml
T019 Result_page.qml
T020 Message_page.qml
```

## Implementation Strategy

### MVP first

1. Setup and Foundational: send T001 to jiro straight away.
2. US1: the new screen does everything jiro's did. Stop and validate against the Go API, then
   commit.
3. This is shippable already. It replaces the Widgets screen with no loss of features.

### Incremental delivery

US2 (language), US3 (brand), US4 (offline and FR-054), US5 (closed, errors, idle), US6
(deployment and FR-055), then Polish. Each one is committed after its Independent Test. If
jiro has already fixed FR-054 or FR-055, mark T037's retry case, T040, T048 and T049 done
with a note.
