---
description: "Tasks for epic 004: look refresh"
---

# Tasks: Look refresh (dark glass, gradients, better fonts, role-aware admin)

**Input**: Design documents from `specs/004-look-refresh/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/look-rendering.md, quickstart.md

**Tests**: Included. The constitution (IV, testable without hardware) and the spec's success criteria (SC-001 contrast, SC-002 no locked items, SC-004 stats) ask for automated checks. Write the tests first and see them fail.

**Organization**: Grouped by user story. The order follows plan.md: US1, US4, then the shared module, then US2, US3, US5, US6. Commit after each story (CLAUDE.md). No push while GitHub is offline.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependency on unfinished tasks)
- **[Story]**: The user story the task belongs to (US1–US6)

---

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Fonts and the skeleton of the shared Qt look module.

- [X] T001 [P] Download IBM Plex Sans and IBM Plex Sans Arabic (github.com/IBM/plex, OFL 1.1).
  - Put the TTF files for weights 400, 500, 600 and 700 in `qt-look/fonts/` (`IBMPlexSans-{Regular,Medium,SemiBold,Bold}.ttf`, `IBMPlexSansArabic-…ttf`), with the release's `LICENSE.txt` (research R2).
  - Record the release version in `qt-look/fonts/README.md`.
- [X] T002 [P] Put the WOFF2 files for the same weights in `admin/static/fonts/`.
  - Write `admin/static/LICENSES.md`, covering IBM Plex (OFL 1.1) and the Lucide icon paths (ISC) (research R2, R11).
- [X] T003 Create `qt-look/CMakeLists.txt`:
  - a static QML module `bq_look`, URI `BankQueue.Look`, with `OUTPUT_DIRECTORY` set;
  - the fonts as resources under `/fonts`;
  - `look_fonts.cpp`;
  - a `tst_look` test, registered only once (`if(NOT TARGET tst_look)`), so that both apps can `add_subdirectory` it (research R4).

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: One implementation of the look rules (contracts/look-rendering.md) for Qt (`qt-look`) and one for the browser (`look.ts`).

**⚠️ CRITICAL**:
- US2 and US3 need T004–T009.
- US1's previews and US5 need T010.
- US4 needs neither and can start right after Phase 1.

- [X] T004 [P] Write `qt-look/tests/tst_look.cpp`, which runs `Look.js` in a `QJSEngine` with no window. It checks:
  - `contrast()` against the WCAG reference pairs (white/black is 21, #777/#FFF is about 4.48);
  - `mix`, `with_alpha` and `pick_text`;
  - `gradient_points(angle, w, h)` at 0°, 90°, 135° and 180°, following the CSS convention (look-rendering §1);
  - `glass_fill` and `glass_border` on light and on dark backgrounds (look-rendering §2, research R5);
  - a contrast sweep of every pair in look-rendering §4, for the three reference palettes in quickstart.md: at least 4.5:1, or 3:1 for the pairs marked large.

  All of it must fail before T005.
- [X] T005 Implement `qt-look/Look.js` (a pure library): `luminance`, `contrast`, `mix`, `with_alpha`, `is_light`, `pick_text`, `glass_fill`, `glass_border`, `glass_highlight`, `gradient_points`, `theme_from(map, defaults)`.
  - `theme_from` returns the effective theme of data-model.md §2.
  - Make T004 pass.
- [X] T006 [P] Create `qt-look/Gradient_fill.qml`:
  - properties `mode` (`none`, `linear` or `radial`, from data-model.md §1 `theme.gradient`), `angle` (`theme.gradient_angle`), `from_color`, `to_color` and `radius`;
  - a `Rectangle` for `none`, a `Shape` + `ShapePath` with `LinearGradient` or `RadialGradient` for the others (research R3, look-rendering §1).
- [X] T007 [P] Create `qt-look/Glass_card.qml`:
  - properties `theme`, `glass` (data-model.md §1 `theme.glass`), `edge_color`, `edge_width`, `glow` and `radius`;
  - the fill, border, top highlight, an accent edge on the start side that mirrors in right-to-left, and an optional `Glow` (look-rendering §2).
- [X] T008 [P] Create `qt-look/Glow.qml`: a `MultiEffect` shadow/glow wrapper that is active only when `GraphicsInfo.api !== GraphicsInfo.Software`, and otherwise shows its source alone (research R6).
- [X] T009 Implement `qt-look/look_fonts.{h,cpp}`:
  - `look_fonts::load_defaults()` registers the bundled Plex fonts and returns the Latin and Arabic family names, never empty, falling back to the application font;
  - add a `tst_look` case for it.
- [X] T010 [P] Write `admin/src/lib/preview/look.ts`, the TypeScript port of the rules: `contrast`, `mix`, `pick_text`, `glass_fill`, `glass_border`, `css_gradient(theme)` (`linear-gradient(<angle>deg, …)` or `radial-gradient(circle farthest-corner, …)`), and `theme_from(settings, defaults)` (data-model.md §2).
  - Add `admin/tests/unit/look.test.ts`, using the same reference values as T004.

**Checkpoint**: `tst_look` and `look.test.ts` pass, and both apps can link `BankQueue.Look`.

---

## Phase 3: User Story 1 - The bank can choose gradients and glass (Priority: P1) 🎯 MVP

**Goal**: Six new theme settings exist in the contract and the API, the Look page edits them, and the previews show them.

**Independent Test**: spec.md US1. As `super`, set a linear gradient and save. Every client receives the values, the kiosk and TV keep working unchanged, and the defaults show no gradient.

- [X] T011 [US1] Add the six keys to `contracts/settings.json`, after `theme.danger`, modelled on `theme.primary`.
  - The keys, as data-model.md §1 defines them: `theme.gradient`, `theme.gradient_angle`, `theme.background_end`, `theme.primary_end`, `theme.glass`, `theme.text_on_danger`. Use the labels and descriptions of data-model.md §1.
  - Change the `brand.font_latin` and `brand.font_arabic` descriptions to name the bundled defaults.
  - Validate the file against `contracts/settings.schema.json`.
- [X] T012 [US1] Run `go generate ./internal/catalog` in `golang/` and check that `diff` against the contract is empty. Then `dev/go-api.sh up HEAD`, and check that:
  - `GET /settings/schema` lists the keys;
  - `PATCH /settings` accepts `theme.gradient_angle=135` and rejects `400` and `#12345`;
  - `/live?client=kiosk` and `?client=display` carry the new values.
- [X] T013 [P] [US1] Add "Waiting for jiro: theme gradient and glass keys (004)" to `contracts/go-api-mismatches.md`, with the list of keys.
- [X] T014 [P] [US1] Add the end-colour pairs (look-rendering §4, pairs 1, 3, 4 and 5) to `admin/src/lib/branding/contrast.ts`, with unit tests in `admin/tests/unit/contrast.test.ts`.
- [X] T015 [US1] Make `admin/src/lib/preview/KioskPreview.svelte` and `TvPreview.svelte` read the new keys through `look.ts`: the gradient background and primary surfaces, glass cards, and `text_on_danger`. Keep the existing preview tests green, and add one for the gradient style string.
- [X] T016 [US1] Add a kiosk fixture case in `apps/ticket-reservation/tests/tst_kiosk_model.cpp` and a TV run with a fixture that holds the new keys, proving that both still behave exactly as before (the keys are ignored).
- [X] T017 [US1] Add an e2e test in `admin/tests/e2e/look-gradient.spec.ts`:
  - as `super`, the Look page shows the six fields;
  - changing the gradient updates both previews before saving;
  - saving reaches `/live`;
  - reset the settings afterwards.
- [X] T018 [US1] Run the US1 Independent Test, mark T011–T018, and commit US1.
  - Done: the API took the keys with no Go change (schema, PATCH range/options/colour checks, `/live` for kiosk and display). The end colours and the angle use `depends_on` so they show only with a gradient. `settings.schema.json`'s key pattern is still camelCase (an older gap, noted for jiro). The previews' big number follows look-rendering §3, so `us05-branding` now expects the readable colour. Admin unit 396, e2e 81, kiosk 6 and TV 8 suites green.

**Checkpoint**: The contract, the API and the admin know the look settings; no screen uses them yet.

---

## Phase 4: User Story 4 - Staff see only what they can edit (Priority: P1)

**Goal**: No role sees a page, group, row or control it can't use (FR-040 to FR-042).

**Independent Test**: spec.md US4. As `admin`: no Look entry, no brand or theme group, no locked row anywhere. As `super`: everything. As `viewer`: read-only real data.

- [X] T019 [P] [US4] Add unit tests in `admin/tests/unit/permissions.test.ts` for `visible_setting(role, def)`, for each role and each `edit_role` (data-model.md §4). Also test that `menu_for('bank_admin')` has no `/branding` and that `can_open('bank_admin', '/branding')` is false.
  - In `admin/tests/unit/groups.test.ts`: `groups_of(defs, role)` drops the brand and theme groups below superadmin.
- [X] T020 [US4] Add `visible_setting` to `admin/src/lib/auth/permissions.ts`, and make the `/branding` route `roles: ['superadmin']`.
- [X] T021 [US4] `admin/src/lib/settings/groups.ts`: `groups_of(defs, role)` keeps only groups with a visible setting. Use it in `admin/src/routes/settings/+page.svelte` and in `settings/[group]` (a hidden group's address shows the not-allowed card).
- [X] T022 [US4] In `admin/src/lib/settings/SettingsForm.svelte` and `SettingRow.svelte`, filter the rows through `visible_setting`.
  - Remove the "🔒 Superadmin only" badge and its keys in `admin/src/lib/i18n/{en,fr,ar}.json`.
  - Keep the read-only banner for roles without `settings.edit`.
- [X] T023 [P] [US4] In `admin/src/routes/displays/+page.svelte` and `admin/src/lib/displays/overrides.ts`, hide override rows the role can't edit, instead of locking them.
- [X] T024 [P] [US4] In `admin/src/routes/profile/+page.svelte`, show the look part of an import (and `profile.import.look_note`) only to the superadmin. Check that the Ticket page no longer shows the `ticket.logo` row to a bank admin while its preview still shows the logo.
- [X] T025 [US4] Add `admin/tests/e2e/role-visibility.spec.ts`, signed in as `admin`, `viewer` and `super` (SC-002): count zero lock badges, no Look menu entry, no brand or theme card, and `/branding` shows not-allowed.
- [X] T026 [US4] Run the US4 Independent Test, the admin unit and e2e suites, and `build:check`; mark T019–T026 and commit US4.
  - Done: the file library stays open to bank admins (their only place to upload service icons and voice packs), as its own menu entry "Files" (`/branding/library`, no Look tab below the superadmin); `route_of` now picks the longest matching route. The profile page's "only the vendor can import the look" note was itself a lock mark (FR-040) and is gone; such a file still fails with its own error. The Look page's read-only mode is gone with its last user. Admin unit 402, e2e 84, initial JS 83.6 kB.

**Checkpoint**: The admin shows each role only what it can use.

---

## Phase 5: User Story 2 - The TV looks modern and stays readable with any palette (Priority: P1)

**Goal**: The TV uses the whole bank look in dark glass, and is readable with any palette (FR-020 to FR-022).

**Independent Test**: spec.md US2. Three palettes, every layout, a called ticket: everything readable, nothing overlapping, behaviour unchanged.

- [X] T027 [P] [US2] Add fixtures `tv-display/tests/fixtures/live-{default,bna-light,bna-dark}.json`: `live.json` with the reference palettes of quickstart.md, plus `brand.logo`, a background asset and font assets.
- [X] T028 [P] [US2] Write `tv-display/tests/tst_qml_pages.cpp` (research R9):
  - build `tv_app` with an unreachable server and a temporary data folder seeded with a fixture;
  - load `BankQueue.Tv/Main` with `failOnWarning`;
  - cover every `display.layout` × 3 palettes;
  - check that the panels (by `objectName`) fit and don't overlap at 1920×1080 and 1280×720;
  - check that the "recent calls" heading colour equals `theme.text`;
  - check that the highlighted call uses `text_on_accent`.

  It must fail before T030.
- [X] T029 [P] [US2] Add `tv-display/tests/tst_brand_assets.cpp`. With a cache folder pre-seeded by sha256, `tv_app` exposes `logo_url`, `background_url`, `font_latin` and `font_arabic` (data-model.md §3), and an ads `retain()` leaves the brand files alone.
- [X] T030 [US2] Update `tv-display/CMakeLists.txt` and `tv-display/src/main.cpp`:
  - `add_subdirectory(../qt-look qt-look)` and link `bq_lookplugin`;
  - `Q_IMPORT_QML_PLUGIN`, `look_fonts::load_defaults()`;
  - register `tst_qml_pages` and `tst_brand_assets`.
- [X] T031 [US2] In `tv-display/src/tvapp.{h,cpp}`:
  - a second `ad_cache` in `<cache_dir>/brand` for the `brand.logo`, `brand.background` and `brand.font_*` assets from `/live.assets` (research R7);
  - fonts loaded once per sha256;
  - the properties `logo_url`, `background_url`, `font_latin` and `font_arabic` (data-model.md §3).
- [X] T032 [US2] Rebuild `tv-display/qml/Main.qml`:
  - a `theme` object from `Look.theme_from(tv.settings)`, with the `display.*_color` fallback (data-model.md §2);
  - a `Gradient_fill` page with the background image over it;
  - a glass header with the logo, the branch name and a large clock;
  - glass-styled connecting and identify overlays;
  - every component receives `theme` instead of `primary` and `accent`.
- [X] T033 [US2] `tv-display/qml/CurrentCall.qml`: a primary-gradient card, the accent card with a `Glow` pulse when highlighted, and the text colours of look-rendering §3 and §6.
- [X] T034 [US2] `tv-display/qml/CallsPanel.qml`:
  - the heading in `theme.text`;
  - glass rows with the service colour as an accent edge, and the live call marked with an accent edge and glow;
  - glass waiting chips with service-colour borders;
  - `objectName`s for the layout test.
- [X] T035 [P] [US2] Update `tv-display/qml/{Ticker,AdPanel,Clock,OfflineDot,I18nLabel}.qml`:
  - the ticker on glass;
  - the ad placeholder on glass;
  - the clock in `theme.text`;
  - `OfflineDot` in `theme.danger`;
  - `I18nLabel` picks `font_arabic` for Arabic and `font_latin` otherwise.
- [X] T036 [US2] Make T028 and T029 pass, and keep the 8 existing suites green.
- [X] T037 [US2] Take screenshots against the Go API (quickstart.md) for the 3 palettes plus one while a ticket is called; check the contrast by eye and with the T004 sweep. Update `tv-display/README.md` (look, fonts, brand cache). Mark T027–T037 and commit US2.

- Done notes (US2):
  - The TV's QML moved into a static module (`bqtv_qml`) so `tst_qml_pages` can load it, as the kiosk does. `/live` `assets` are now kept by `state_store` (and in the saved state).
  - Logo: `brand.logo_mono` first, then `brand.logo`, as the admin's TV preview already did (data-model §3 updated). A bank Arabic font falls back to the bundled Plex Arabic, never to the bank's Latin font.
  - `tv.default_settings` (the contract's defaults) is what an invalid colour falls back to. `Look.number_color` and `Look.primary_ends` were added; the contrast sweep now checks the number colour the screens really use (both ends at once), in `Look.js` and `look.ts`.
  - `Glass_card` takes a `border_color` (the waiting chips carry the service colour).
  - Screenshots: taken against a throwaway Go API on port 8081 built from this branch, because the shared dev API had been restarted from a version without the new keys. Default, BNA light and BNA dark, at rest and with a called ticket: every text readable; on both BNA palettes the green accent misses 3:1 on the green primary, so the big number is white. Offscreen screenshots use the software renderer, so they show no shadow or glow.
  - TV: 11 suites green (8 + `tst_brand_assets`, `tst_qml_pages` with 40 cases, `tst_look`), here and in the `qt-build` Debian 13.8 container.
  - The TV now builds `../qt-look`: `build-iso.sh` hashes `qt-look` with the Qt apps, and the `qt-build` image gets the Shapes, Effects and Multimedia QML modules the screen test loads. With no sound server (a container) Qt Multimedia warns once; `tst_qml_pages` lets that one warning through.

**Checkpoint**: The TV is readable and modern with any palette.

---

## Phase 6: User Story 3 - The kiosk gets the same glass look (Priority: P2)

**Goal**: Every kiosk screen in dark glass, with flow, timings and texts unchanged (FR-030).

**Independent Test**: spec.md US3. Three palettes, French and Arabic, every screen.

- [X] T038 [P] [US3] Add to `apps/ticket-reservation/tests/tst_kiosk_model.cpp`:
  - `theme()` exposes `primary_end`, `background_end`, `text_on_danger`, `gradient`, `gradient_angle`, `glass` and `is_light`;
  - invalid values fall back to the catalog defaults (data-model.md §1 `theme.gradient`, `theme.gradient_angle`, `theme.background_end`, `theme.primary_end`, `theme.glass`, `theme.text_on_danger`; data-model.md §2).

  In `tst_qml_pages.cpp`: every page loads without warnings with glass on and off, each gradient mode, and the 3 palettes; the offline label uses `text_on_danger`.
- [X] T039 [US3] Update `apps/ticket-reservation/CMakeLists.txt` (`add_subdirectory(../../qt-look qt-look)`, link, import the plugin) and `src/kiosk_view.cpp` (the default families come from `look_fonts::load_defaults()` instead of the application font).
- [X] T040 [US3] Extend `theme()` in `apps/ticket-reservation/src/kiosk_model.{h,cpp}` with the new keys and `is_light` (data-model.md §2). Make T038's model cases pass.
- [X] T041 [US3] Update `apps/ticket-reservation/qml/Main.qml`, `Header_bar.qml` and `Offline_marker.qml`:
  - a `Gradient_fill` background under the background image;
  - a primary-gradient header;
  - the offline strip in `danger` with `text_on_danger`;
  - a 150 ms fade between pages (look-rendering §6).
- [X] T042 [US3] Update `apps/ticket-reservation/qml/{Big_button,Service_button,Language_bar,Category_page}.qml`:
  - Make `admin/src/lib/preview/KioskPreview.svelte`'s service buttons match (glass with the service colour as the edge) and update `admin/tests/e2e/us07-kiosk-ticket.spec.ts`, which checks the service colour as the button fill.
  - glass service buttons with the service colour as the accent edge and glow;
  - gradient primary buttons;
  - press scale 0.97 over 120 ms.
- [X] T043 [US3] Update `apps/ticket-reservation/qml/{Start_page,Result_page,Message_page,Closed_page,Idle_page,Working_overlay}.qml` to use glass cards. The ticket number colour comes from `Look.pick_text` (look-rendering §3).
- [X] T044 [US3] Make T038 pass and keep all 6 suites green. Take screenshots of the 3 palettes in fr and ar (start, category, result, printer failure, idle, closed), mark T038–T044 and commit US3.

- Done notes (US3):
  - OK, every priority category and the selected language are primary surfaces (FR-030); "Retour", the other languages and the services are glass. A service without a colour gets the accent on its edge.
  - The ticket number uses `Look.number_color` (the 3:1 rule on every colour behind the card) instead of `Look.pick_text`. The print result stays on the page, not on the card, where `danger` is checked.
  - Two layout fixes: with three priority choices, "Retour" was below a 1280×800 screen; the result page with a printing failure is tighter, so that "OK" stays on the screen in both languages (Plex Arabic has tall lines). `tst_qml_pages` checks both.
  - Theme colours are now `#RRGGBB` only, as in the contract and `Look.js`.
  - Screenshots: every page × 3 palettes × fr and ar, on the software renderer, and on the GPU in a virtual KWin. The GPU showed the service glow through the glass, behind the text: it is drawn at 50 %, and the text keeps more than 7:1 on the sampled buttons with a pure yellow, black or white service.
  - `Glow.qml` drew every shadow at full opacity (`MultiEffect` reads the alpha of `shadowColor` as a tint strength): it now sets `shadowOpacity`. The TV's card shadows become as soft as look-rendering §2 says; its call glow is unchanged.
  - The admin's kiosk preview follows: glass services with a coloured edge, and the selected language on the primary surface.

**Checkpoint**: The kiosk and the TV share one look.

---

## Phase 7: User Story 5 - The admin looks modern, wears the bank's identity, and its statistics tell a story (Priority: P2)

**Goal**: The bank's logo, colours, gradient and fonts across the admin, live; a statistics dashboard; durations fixed (FR-050 to FR-054).

**Independent Test**: spec.md US5 and quickstart.md "By hand", steps 4 to 6.

- [X] T045 [P] [US5] Add unit tests:
  - `admin/tests/unit/stats-query.test.ts`: `is_duration_metric('avg_wait_sec')` is true, and `previous_period` with the change formatting, including "—" when the previous value is 0 (data-model.md §5);
  - `admin/tests/unit/bank-look.test.ts`: the theme maps to the CSS variables of research R11, muted text falls back to `text` when it would fail 4.5:1, and inputs stay solid.
- [X] T046 [US5] Write `admin/src/lib/look/bank_look.svelte.ts`:
  - read the global effective `theme` and `brand` settings after sign-in, with a fallback to `/live?client=dashboard` for roles that can't read settings (check the agent);
  - re-read on each `settings` event;
  - apply the CSS variables on `<html>`;
  - cache in `localStorage` `bq.admin.look` for `/login`;
  - load the bank fonts through `admin/src/lib/branding/fonts.ts`, falling back to Plex (research R11).
- [X] T047 [US5] `admin/src/app.css`:
  - `@font-face` for the Plex WOFF2 files (`font-display: swap`);
  - the token defaults equal the contract's neutral theme;
  - glass card, button and sidebar styles driven by the variables;
  - larger radii and real shadows;
  - charts read `--series-1..4`.
- [X] T048 [P] [US5] Create `admin/src/lib/ui/Icon.svelte` with about 16 inline SVG icons (Lucide paths, ISC, noted in `admin/static/LICENSES.md`).
- [X] T049 [US5] Rebuild the shell in `admin/src/routes/+layout.svelte` and `admin/src/routes/login/+page.svelte`:
  - a header with the bank logo and name, the branch selector, the language and the user;
  - a sidebar with icons and a glass active state;
  - the login page uses the cached look.
- [X] T050 [US5] Fix `is_duration_metric` in `admin/src/lib/stats/query.ts` (match `_sec`) and use it on the page instead of `f.endsWith('Sec')`. Add `previous_period` (data-model.md §5).
- [X] T051 [P] [US5] Charts:
  - `admin/src/lib/charts/LineChart.svelte` becomes an area chart with up to 2 series, a hover crosshair and a tooltip;
  - new `DonutChart.svelte` for each service's share, with a legend;
  - restyle `BarChart.svelte`;
  - unit tests for the tooltip value lookup in `admin/tests/unit/charts.test.ts`.
- [X] T052 [US5] Rebuild `admin/src/routes/stats/+page.svelte`:
  - a toolbar with the period controls and the export buttons;
  - headline cards (icon, value, change against the previous period, coloured good or bad);
  - an issued/served area chart;
  - a waiting-time chart;
  - a service-share donut;
  - the breakdown table.

  Fetch the current and previous periods in parallel.
- [X] T053 [US5] Add e2e tests:
  - `admin/tests/e2e/stats-dashboard.spec.ts`: times show as min/s and the change badges are present;
  - `admin/tests/e2e/bank-look.spec.ts`: after a PATCH of `theme.primary` as `super`, an open page's `--primary` follows within 5 s and the header shows the logo.

  Also run `npm run build:check` (≤ 300 kB) and the offline-build test.
- [X] T054 [US5] Run the US5 Independent Test with the BNA light palette and logo, plus Arabic, mark T045–T054 and commit US5.
- [X] T054a [US5] After the user's review (FR-055): file cards that stay readable, the grouped menu (`group` and `parent` in `admin/src/lib/auth/permissions.ts`), ads and playlists as tabs of one page, the settings list in sections without duplicates.

**Checkpoint**: All three apps share the bank's identity in dark glass.

---

## Phase 8: User Story 6 - The installed machine has everything for the new look (Priority: P3)

**Goal**: The installer has the effects module and the fonts; the demo palette is ready (FR-060, FR-061).

**Independent Test**: spec.md US6. The rebuilt apps run in a Debian 13 container that has only the installer's packages.

- [X] T055 [US6] Add `qml6-module-qtquick-effects` to `QT_PKGS` in `build-iso.sh` (research R6).
- [X] T056 [US6] Run `build-qt-apps.sh` through the docker shim (memory: local build tooling). Every ctest, `tst_look` and the TV `tst_qml_pages` included, must pass in the container. Then run the kiosk and the TV offscreen in a `debian:13.8` container with only `QT_PKGS` and `runtime-packages.txt`: no missing `QtQuick.Effects` or `QtQuick.Shapes`, and take screenshots.
- [X] T057 [P] [US6] Check the font licences ship with the fonts: `qt-look/fonts/LICENSE.txt` is compiled into the Qt binaries' resources next to the fonts (`:/fonts/LICENSE.txt`), and `admin/static/LICENSES.md` is in the built admin.
- [X] T058 [US6] Set the BNA dark gradient palette from quickstart.md, with the logo, on the dev API as data. Take the final screenshots of the kiosk, the TV and the admin. Mark T055–T058 and commit US6.

- Done notes (US6):
  - Runtime check: a `debian:13.8` container with only `QT_PKGS` and `runtime-packages.txt`. The kiosk (start and result pages, fr and ar) and the TV (at rest and with a called ticket) run with no missing QML module. Without `qml6-module-qtquick-effects` the TV does not load at all, on the software renderer too.
  - The ISO itself was not built or installed: this machine has no xorriso or VM.
  - The BNA logo with grey lettering disappears on the dark palette. The demo uses the bank's square mark, already in its file library. A bank with a dark palette needs a logo made for dark backgrounds (`brand.logo_mono`).

---

## Phase 9: Polish & Cross-Cutting Concerns

- [X] T059 [P] Check client-agnosticism (FR-012). Grep `qt-look/`, `tv-display/qml`, `apps/ticket-reservation/qml` and `admin/src` for colour literals and bank names. Each hit must be a contract default, a test, or neutral (`transparent`, black shadow).
- [X] T060 [P] Documentation:
  - write `qt-look/README.md` (the rules, how to include it);
  - update the look sections in `apps/ticket-reservation/README.md`, `tv-display/README.md` and `admin/README.md`;
  - add a "look" line to `dev/README.md` if `check-all.sh` changes.
- [X] T061 Make sure `dev/check-all.sh` runs `tst_look` (through the kiosk and TV parts), and run it in full: go, admin, tv, kiosk.
- [X] T062 Run every quickstart.md section. Tick the TODO items, and update `checklists/requirements.md` if anything changed.

- [X] T063 Ready-made palettes on the Look page (FR-056, asked by the user after the review): `admin/src/lib/branding/palettes.ts` and `PalettePicker.svelte`, with the unit tests `palettes.test.ts` (complete, named, readable, nothing saved) and an e2e case in `look-gradient.spec.ts`.

- Done notes (polish):
  - The literals left are contract defaults, tests, or neutral (letterbox, device frame, transparency pattern, printed ticket). Three were not and are fixed: the white letter on service colours (`ServiceCode.svelte` picks white or black), the old blue offered for a new service (now the bank's primary), and the TV preview's white ad area. The TV preview's ticker is now on glass like the TV's.
  - `check-all.sh` follows `BQ_API_URL`, so a run no longer has to wipe the developer's database.
  - Last run (2026-12-16): admin type check, 436 unit and 91 e2e tests, first page 93.3 kB of 300; TV 11 suites, kiosk 7 suites, here and in the Debian container; Go vet and build in the Go container. A running TV applied a saved look in about 0.1 s.
  - Left for people: smoothness on the target hardware (SC-006) and the user's side-by-side review (SC-007).

---

## Dependencies & Execution Order

### Phase dependencies

- **Setup (T001–T003)**: no dependency.
- **Foundational (T004–T010)**: needs Setup. It blocks US2 and US3 (T004–T009), and US1's previews and US5 (T010).
- **US1 (T011–T018)**: T011–T014 can start after Setup; T015 needs T010.
- **US4 (T019–T026)**: independent of everything else; it can start at once.
- **US2 (T027–T037)**: needs T004–T009 and US1 (the keys exist).
- **US3 (T038–T044)**: needs T004–T009 and US1. It can run beside US2 (different folders).
- **US5 (T045–T054)**: needs T010 and US1; it benefits from US4 (same shell files, so do US4 first).
- **US6 (T055–T058)**: needs US2 and US3.
- **Polish (T059–T062)**: last.

### Inside each story

Tests first and failing, then the model or state, then the QML or components, then screenshots, then the commit.

### Parallel opportunities

- **Setup**: T001 and T002.
- **Foundational**: T004 and T010; T006, T007 and T008 once T005 exists.
- **US1**: T013 and T014.
- **US4**: T019, T023 and T024.
- **US2**: T027, T028 and T029, then T035 beside T033 and T034.
- **US2 and US3** can be worked in parallel after the foundation.
- **US5**: T045, T048 and T051.

## Parallel Example: User Story 2

```bash
# Tests and fixtures together:
Task: "T027 fixtures live-{default,bna-light,bna-dark}.json in tv-display/tests/fixtures/"
Task: "T028 tst_qml_pages.cpp in tv-display/tests/"
Task: "T029 tst_brand_assets.cpp in tv-display/tests/"
# Then the small components beside the big ones:
Task: "T035 Ticker/AdPanel/Clock/OfflineDot/I18nLabel"
```

## Implementation Strategy

### MVP first

1. Setup and Foundational.
2. US1 (the settings exist and the previews show them).
3. US4 (a quick, visible win for every staff user).

Stop and show the user.

### Then

US2 (the TV, the screen that was called "bad") → US3 (kiosk) → US5 (admin look and stats) → US6 (packaging) → Polish. Commit after each story; take screenshots with the three reference palettes at the end of each visual story.

### Notes

- Contract keys stay "waiting for jiro" until he agrees, as with 003's two texts.
- The dev API settings are put back after each test run, except the final demo palette in T058, which is the point of that task.
