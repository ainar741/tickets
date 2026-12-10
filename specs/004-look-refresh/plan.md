# Implementation Plan: Look refresh (dark glass, gradients, better fonts, role-aware admin)

**Branch**: `rania018/look-refresh` (stacked on `rania018/kiosk`) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/004-look-refresh/spec.md`

## Summary

Give the kiosk, the TV and the admin a "dark glass" tech look that the bank's own theme still drives. Six new superadmin theme settings make it possible (gradient style and angle, two end colours, glass on/off, text on danger). They use types the Go API already validates, so the API only needs its embedded catalog refreshed.

A new shared Qt module, `qt-look` (QML URI `BankQueue.Look`), holds what both screens share:
- the look rules: the gradient geometry, the glass derived from the bank's colours, and contrast-safe text choice;
- the bundled IBM Plex fonts;
- a MultiEffect glow that switches itself off on the software renderer.

What each part gets:
- **TV**: rebuilt on the bank's full theme, logo, background and fonts. A second instance of its sha256 file cache fetches the brand assets.
- **Kiosk**: restyled with the same module.
- **Admin**:
  - every role sees only what it can use (one `visible_setting` rule);
  - the bank's logo, colours, gradient and fonts in the same dark-glass style, applied live,
    with Plex served locally as the default font and inline icons;
  - a statistics dashboard with period comparison, tooltips, a wait chart and a service-share donut;
  - the duration bug is fixed.

## Technical Context

**Language/Version**: C++17 and QML (Qt 6.8, Debian trixie) for the kiosk, the TV and `qt-look`. TypeScript and Svelte 5 (SvelteKit static SPA) for the admin. Go 1.x API: catalog refresh only.

**Primary Dependencies**:
- Qt Quick, Qml and Shapes, all already used or packaged.
- **QtQuick.Effects** is new: `qml6-module-qtquick-effects` 6.8.2. It is in Debian 13 and already in the build image, and is added to the ISO's `QT_PKGS`.
- IBM Plex Sans and IBM Plex Sans Arabic (OFL 1.1), committed as TTF (Qt) and WOFF2 (admin). Debian has no package for them (research R2).
- Admin: no new npm dependency. Icon paths are copied from Lucide (ISC).

**Storage**: Settings in the existing database through the API. The TV's brand assets go in `<cache_dir>/brand/<sha256>`.

**Testing**:
- QtTest offscreen through ctest:
  - new `tst_look` (JS maths and contrast sweep);
  - new TV `tst_qml_pages`;
  - the existing kiosk suites.
- Admin: Vitest unit tests, Playwright e2e against the Go API, `build:check` size budget, and the offline-build test.
- All of it through `dev/check-all.sh`.

**Target Platform**: The branch machine (Debian 13, Wayland, touchscreen plus HDMI TV, GPU through Mesa), and staff browsers on the LAN.

**Project Type**: Two Qt Quick apps sharing a QML module, plus a SPA.

**Performance Goals**: Smooth TV animation at 1080p on branch hardware: the glow pulse and the ticker with no visible stutter (SC-006). No backdrop blur. At most 3 MultiEffect items on screen. The admin's first page stays ≤ 300 kB gzip JS.

**Constraints**:
- Offline: fonts and icons are bundled.
- Client-agnostic: no bank values in code.
- Contrast ≥ 4.5:1 for body text and 3:1 for large text, with every palette.
- Qt 6.8 from Debian only.
- The contract change needs jiro's agreement.

**Scale/Scope**:
- 6 new settings.
- 1 new shared module of about 5 files.
- TV: about 9 QML files reworked.
- Kiosk: about 13 QML files restyled.
- Admin: about 15 files (shell, settings rendering, stats, previews).

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | How this plan complies | Status |
|---|---|---|
| I. Contract-First | The six keys go into `contracts/settings.json` first (data-model §1), with existing types. Go only refreshes its embedded copy (`go generate`). The change is listed in `contracts/go-api-mismatches.md` for jiro to agree. | PASS (pending jiro's agreement, as for 003's two texts) |
| II. Offline-First | Fonts are bundled in each binary and in the admin's static files. Brand assets go through a sha256 cache on the TV, as they already do on the kiosk. No network font or CDN. | PASS |
| III. REST changes state, /events says what changed | No new endpoint. A look change is a settings change, picked up through `/events` and a re-read of `/live` (measured: 9 ms to the event). | PASS |
| IV. Testable without hardware | All checks run offscreen: the JS maths, the contrast sweep, the QML load and layout tests. Effects switch off on the software renderer. | PASS |
| V. Simplicity / minimal footprint | One shared module instead of two copies. No new runtime library beyond the Debian effects module. No admin dependency. | PASS (see Complexity Tracking) |
| VI. Client-Agnostic | Every colour comes from `theme.*`, in the admin too. Defaults stay neutral (the current navy and gold). BNA exists only as dev data. Glass tints are derived from the bank's own colours (research R5). | PASS |
| Product: Qt 6.8 from Debian only | MultiEffect and Shapes are in Qt 6.8; `qml6-module-qtquick-effects` 6.8.2 is in trixie. | PASS |
| Product: tickets never in Arabic | Not touched. | PASS |

Re-check after Phase 1: still PASS. The design adds no endpoint, no new kind of value and no bank literal.

## Project Structure

### Documentation (this feature)

```text
specs/004-look-refresh/
├── plan.md               # this file
├── research.md           # R1–R11
├── data-model.md         # new settings, effective theme, TV state, admin visibility, period comparison
├── quickstart.md         # checks, reference palettes, screenshots
├── contracts/
│   └── look-rendering.md # fills, glass, text colours, contrast pairs, fonts, motion
├── checklists/requirements.md
└── tasks.md              # /speckit-tasks
```

### Source Code (repository root)

```text
contracts/settings.json                 # + 6 theme keys, brand.font_* descriptions
contracts/go-api-mismatches.md          # + "waiting for jiro: theme gradient/glass keys"
golang/internal/catalog/settings.json   # go generate copy
golang/internal/handler/dev.go          # (optional) demo seed values for the new keys

qt-look/                                # NEW shared Qt module, URI BankQueue.Look
├── CMakeLists.txt                      # static QML module bq_look + resources + tests
├── Look.js                             # luminance, contrast, mix, with_alpha, pick_text,
│                                       # glass_fill/border, gradient_points, theme_from()
├── Gradient_fill.qml                   # none / linear / radial, radius
├── Glass_card.qml                      # fill, border, highlight, accent edge, optional glow
├── Glow.qml                            # MultiEffect wrapper, off on the software renderer
├── look_fonts.{h,cpp}                  # registers the bundled Plex fonts, returns the families
├── fonts/IBMPlexSans-*.ttf, IBMPlexSansArabic-*.ttf, LICENSE.txt
└── tests/tst_look.cpp                  # QJSEngine: maths + contrast sweep over 3 palettes

tv-display/
├── CMakeLists.txt                      # add_subdirectory(../qt-look), link, tst_qml_pages
├── src/tvapp.{h,cpp}                   # brand cache, logo_url, background_url, font_latin/arabic
├── src/main.cpp                        # look_fonts::load_defaults()
├── qml/Main.qml                        # theme object, gradient background, glass header
├── qml/CallsPanel.qml, CurrentCall.qml, Ticker.qml, AdPanel.qml, Clock.qml,
│   I18nLabel.qml, OfflineDot.qml       # theme-driven colours, glass, fonts
└── tests/tst_qml_pages.cpp             # NEW

apps/ticket-reservation/
├── CMakeLists.txt                      # add_subdirectory(../../qt-look), link
├── src/kiosk_model.{h,cpp}             # theme(): new keys, gradient/glass/is_light
├── src/kiosk_view.cpp                  # default fonts from look_fonts
├── qml/*.qml                           # Glass_card / Gradient_fill everywhere
└── tests/tst_kiosk_model.cpp, tst_qml_pages.cpp   # new keys, glass on/off

admin/
├── static/fonts/*.woff2, static/LICENSES.md
├── src/app.css                         # tokens fed by the bank look, glass utilities, @font-face
├── src/lib/look/bank_look.svelte.ts    # NEW: global theme → CSS variables, live, cached for /login
├── src/routes/+layout.svelte           # sidebar with icons, header with brand logo/name
├── src/lib/ui/Icon.svelte              # NEW inline SVG icons
├── src/lib/auth/permissions.ts         # visible_setting, /branding → superadmin
├── src/lib/settings/{groups.ts,SettingsForm.svelte,SettingRow.svelte}  # filter, no lock badge
├── src/routes/settings/+page.svelte, displays/+page.svelte, profile/+page.svelte
├── src/lib/stats/query.ts              # duration fix, previous_period
├── src/lib/charts/{LineChart,BarChart,DonutChart}.svelte  # area + tooltip, donut
├── src/routes/stats/+page.svelte       # headline cards, charts, toolbar export
├── src/lib/preview/{look.ts,TvPreview.svelte,KioskPreview.svelte}
├── src/lib/branding/contrast.ts        # end-colour pairs
└── tests/unit/*, tests/e2e/*           # visibility, stats, previews

build-iso.sh                            # QT_PKGS += qml6-module-qtquick-effects
```

**Structure Decision**: Keep the three apps where they are, and add one shared Qt module, `qt-look/`, at the top level. Both Qt projects include it with `add_subdirectory`; `build-qt-apps.sh` already mounts the whole repo. The admin gets its own copy of the fonts in web format and its own TypeScript version of the rules (`lib/preview/look.ts`), because it can't run QML. The same `look.ts` drives both the previews and the admin's own bank look.

## Story order and checkpoints

1. **US1, contract**: the keys, `go generate`, the API rebuilt, the admin contrast pairs. Checkpoint: the Look page shows the new fields; the kiosk and TV ignore them.
2. **US4, admin roles**: independent and small. It ships early.
3. **`qt-look` module** (foundation for US2 and US3): `tst_look` passes.
4. **US2, TV**, then **US3, kiosk**. Each ends with screenshots for the three palettes.
5. **US5, admin look and statistics**.
6. **US6, packaging**: `QT_PKGS`, `build-qt-apps.sh` through the docker shim, the runtime-container smoke test, the BNA dark demo palette.

Commit after each story (CLAUDE.md). No push while GitHub is offline.

## Complexity Tracking

| Addition | Why needed | Simpler alternative rejected because |
|---|---|---|
| New top-level `qt-look/` module shared by two CMake projects | The glass, gradient and contrast rules and 1.2 MB of fonts are needed identically by the kiosk and the TV | Copying them into each app doubles the fonts and lets the two screens drift apart |
| New Debian runtime package `qml6-module-qtquick-effects` | The glow and soft shadows are part of the requested look | Pre-blurred PNG shadows are fixed in colour and need an asset pipeline; plain borders lose the "tech" feel |
| A second `ad_cache` instance on the TV for brand assets | `retain()` for ads must never delete the logo and fonts | A shared cache with a merged keep-set couples the ad scheduling to the branding |
