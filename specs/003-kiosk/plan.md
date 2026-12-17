# Implementation Plan: Kiosk screen ("Take a ticket")

**Branch**: `rania018/kiosk` (stacked on `jiro-claude`) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/003-kiosk/spec.md`

## Summary

This epic replaces jiro's Qt Widgets `kiosk_window` in `apps/ticket-reservation` with a Qt
Quick screen in the same app. The screen wears the bank's brand:
- the services follow the template the bank chose (grid, list or large buttons);
- the colours, fonts, logo and background come from the bank's settings;
- an idle screen shows when nobody touches the kiosk;
- all language names and texts come from the bank's catalog.

The kiosk also comes up with its last known state when the server is down.

All screen logic sits in a testable `kiosk_model` in the existing `kiosk_core` library, and
QML only draws. jiro's `api_client`, `texts` and `ticket_printer` stay. They are extended in
four ways:
- the state is saved to disk and loaded at start-up;
- assets are cached on disk, verified by sha256;
- a failed `/live` read is retried (bug FR-054);
- the printer gets a real CP1252 encoder (bug FR-055).

Installation does not change.

## Technical Context

**Language/Version**: C++17, QML (Qt 6.8, Debian trixie)

**Primary Dependencies**: Qt Core, Gui, Network and Widgets, all already used. Qt Quick and
Qml are new for the executable; the build container already has them, and their runtime
modules are already in the ISO.

**Storage**: Files only.
- `<data_dir>/state.json` holds the last `/live` and status.
- `<cache_dir>/<sha256>` holds the images and fonts.

**Testing**: QtTest on `QT_QPA_PLATFORM=offscreen` through ctest, run by
`build-qt-apps.sh`.
- A local `QTcpServer` fake stands in for the network cases.
- The existing tests that use a live API still run when `BQ_API_URL` is set.

**Target Platform**: Debian 13 kiosk machine with a Wayland touchscreen, under the screen
manager or `cage` alone.

**Project Type**: Desktop app (one Qt executable, plus a static logic library).

**Performance Goals**:
- The confirmation shows within 2 s of a tap (SC-002); the round trip is on the LAN.
- A branding change shows within 5 s (SC-004/005).
- After a restart without the server, the last state shows within 5 s (SC-006).

**Constraints**: All of the following come from the constitution.
- Offline: the last state and cached assets are used, reconnects back off from 1 s to 30 s,
  and times follow the server's clock.
- Nothing about a bank is written in the code.
- ar/fr/en, with Arabic right to left.
- Touch only.
- snake_case names.

**Scale/Scope**:
- Seven pages: idle, start, closed, category, working, result and message.
- Three templates.
- About 15 services at most.
- One kiosk per machine.

## Constitution Check

*GATE: checked before Phase 0 research, and again after Phase 1 design.*

| Principle | Check | Status |
|-----------|-------|--------|
| I. Contract-first | The kiosk relies only on `contracts/`: `/live`, `/events`, `/tickets`, the branch status, `/assets/{id}/file`, `settings.json` and `strings.json`. It needs two new texts, `kiosk.note_number` and `kiosk.ok`, which are added to `contracts/strings.json` in their own commit and agreed with jiro before the screen uses them ([contracts/kiosk-ui.md](contracts/kiosk-ui.md) §1). | ✅ (agreement pending) |
| II. Offline-first | The state is saved and restored (R5). Assets are cached and verified by sha256 (R4). The offline marker stays, and the existing 1 s → 30 s backoff now also covers a failed `/live` read (R6). Times shown come from the server's clock (R8). | ✅ |
| III. REST + /events | Ticket issuing goes through REST, and `/live` is read on events and on reconnect. One exception predates this epic: jiro reads the branch status every 60 s on a timer (R10). | ⚠️ justified below |
| IV. Testable without hardware | The page flow, timers, texts, theme, cache, saved state and bug fixes all have offscreen QtTest coverage. A QML load test covers each page and template. Touch mapping and the real printer are manual checks in the new `apps/ticket-reservation/README.md`. | ✅ |
| V. Simplicity | One executable, as before. Qt Quick comes from Debian and its runtime modules are already in `QT_PKGS`. No shared library is pulled out of the TV app (R4). | ✅ |
| VI. Client-agnostic | Colours, fonts, logo, background, texts, language names and templates come from settings, texts and assets, with defaults embedded from `contracts/` (R3). jiro's hard-coded language names and `#B00020` red are removed. | ✅ |
| Product: tickets never in Arabic | `ticket_printer` is unchanged apart from the encoder. | ✅ |

**Post-design re-check**: the design adds no package, keeps the API surface as it is, and
adds only data-driven UI. The result is the same: passes, with the R10 exception.

## Project Structure

### Documentation (this feature)

```text
specs/003-kiosk/
├── spec.md
├── plan.md              # this file
├── research.md          # R1–R12
├── data-model.md        # server state, saved state, cache, screen model
├── quickstart.md        # how to validate
├── contracts/
│   └── kiosk-ui.md      # new texts, API use, env vars, QML boundary
├── checklists/requirements.md
└── tasks.md             # /speckit-tasks
```

### Source Code

```text
contracts/strings.json                  # + kiosk.note_number, kiosk.ok (own commit, agreed with jiro)

apps/ticket-reservation/
├── CMakeLists.txt                      # + Quick/Qml for the exe, qml module, contract resources, new tests
├── README.md                           # new: build, offscreen tests, env vars, manual hardware checks
├── src/
│   ├── api_client.{h,cpp}              # + saved state (R5), /live retry (R6), assets via asset_store
│   ├── texts.{h,cpp}                   # + fallback to embedded catalog defaults (R3)
│   ├── catalog.{h,cpp}                 # new: settings.json / strings.json defaults, language labels
│   ├── asset_store.{h,cpp}             # new: sha256-verified disk cache (R4)
│   ├── kiosk_model.{h,cpp}             # new: pages, timers, theme, services, texts → QML (R2)
│   ├── ticket_printer.{h,cpp}          # + cp1252 encoder (R7)
│   ├── kiosk_view.{h,cpp}              # new (exe): QQuickView, fonts, full screen, headless hooks
│   ├── main_window.{h,cpp}             # show_kiosk() hands over to kiosk_view
│   ├── kiosk_window.{h,cpp}            # deleted
│   └── config.h, setup_wizard.*, main.cpp   # unchanged (main.cpp: maybe BQ_KIOSK_LANG only)
├── qml/
│   ├── Main.qml                        # theme, background, direction, page switch, offline marker
│   ├── Header_bar.qml  Language_bar.qml  Offline_marker.qml
│   ├── Start_page.qml                  # welcome + services in the chosen template
│   ├── Service_button.qml              # one delegate, sized per template
│   ├── Category_page.qml  Working_overlay.qml  Result_page.qml
│   ├── Message_page.qml  Closed_page.qml  Idle_page.qml
└── tests/
    ├── fixtures.h                      # + kiosk /live fixture (services, categories, theme, texts)
    ├── fake_server.h                   # new: QTcpServer HTTP fake (/events, /live, /assets)
    ├── tst_kiosk_model.cpp  tst_asset_store.cpp  tst_qml_pages.cpp   # new
    └── tst_api_client.cpp  tst_ticket_printer.cpp  tst_texts.cpp     # extended
```

**Structure Decision**: Everything stays inside `apps/ticket-reservation`, as the spec
decided.
- Logic goes into the existing `kiosk_core` static library, which the tests link.
- QML and `kiosk_view` go into the executable, as a `qt_add_qml_module` with URI
  `BankQueue.Kiosk`.
- File names follow the project's snake_case rule. The QML files use `Upper_snake` because
  QML type names must start with a capital letter, the forced exception the rule allows.
- Nothing changes in the installer scripts.

## Delivery order (maps to user stories)

The story numbers below are the spec's.

1. **Setup**: add the contract texts `kiosk.note_number` and `kiosk.ok` to
   `contracts/strings.json`, in their own commit, agreed with jiro. Then the CMake changes,
   `catalog`, the fixtures and `fake_server.h`.
2. **US1, take a ticket**:
   - `kiosk_model` and `kiosk_view`;
   - the start, category, working, result and message pages;
   - the 8 s confirmation, or 20 s after a print failure, with "OK";
   - the busy guard and live counts;
   - `kiosk_window` removed, the headless hooks kept, and the wizard hand-over.

   jiro's behaviour is matched first, in the default look and the `grid` template.
3. **US2, language**:
   - language labels from the catalog;
   - texts that fall back to the default language and then the catalog;
   - Arabic right to left with the Arabic font;
   - the reset to the default language at the start.
4. **US3, brand and layout**:
   - the theme, all three templates, the header, background and welcome text;
   - `asset_store`, fonts and service icons.
5. **US4, offline**:
   - `state.json` saved and loaded;
   - assets served from the disk cache;
   - the offline marker and offline tap;
   - the server clock (R8);
   - bug FR-054, the `/live` retry, which belongs here because it is about staying online.
6. **US5, closed, errors and idle**:
   - the closed page with the opening time;
   - every refusal text, plus the 10 s no-answer case;
   - the idle page in each of its three modes, and touch to wake.
7. **US6, deployment**:
   - check that `build-qt-apps.sh` builds and tests the app, and that the ISO runs it and
     the wizard;
   - write the README;
   - bug FR-055, the CP1252 encoder, which belongs here because it is about the printed
     ticket.

If jiro has already fixed FR-054 or FR-055, that task is dropped.

Each story ends with green offscreen tests and its Independent Test, then a commit. Pushing
waits until GitHub login works again.

## Complexity Tracking

| Violation | Why Needed | Simpler Alternative Rejected Because |
|-----------|------------|-------------------------------------|
| The branch status is polled every 60 s (Principle III), as in jiro's existing `api_client` | Opening and closing happen with time, and the Go API sends no event for them | Working out open or closed on the kiosk from `hours.*` would copy the server's holiday and last-ticket rules into a second place. The real fix is a server event at opening and closing time; that is for the Go API, outside this epic. |
