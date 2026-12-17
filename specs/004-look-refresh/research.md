# Research: Look refresh (004)

## R1. New look settings and the server

- **Finding**:
  - The Go API embeds its own copy of `contracts/settings.json`
    (`golang/internal/catalog/catalog.go`, `//go:embed`, refreshed by `go generate`). It has no
    list of keys, and `Validate_setting` switches on the setting *type*.
  - `color` (`^#[0-9A-Fa-f]{6}$`), `enum`, `integer` with min/max, and `boolean` already exist.
  - The TV reads its defaults from its own embedded copy of the contract
    (`tv-display/src/settingsdefaults.*`), and the kiosk does the same (`catalog`). The admin
    reads them from `GET /settings/schema`.
- **Decision**: Add six keys of existing types to the `theme` group, modelled on
  `theme.primary` (data-model.md §1), with `edit_role: superadmin`, scopes `global` and `branch`,
  and audience `dashboard`, `display`, `kiosk` and `counter`. Then run `go generate` and
  rebuild the API.
  - Also record the change in `contracts/go-api-mismatches.md` ("Waiting for jiro"), because
    the constitution's Principle I says jiro has to agree.
- **Rationale**:
  - No Go code changes.
  - An app that doesn't know a key ignores it.
  - The admin Look page renders the `theme` group generically, so the new keys show up there
    on their own.
- **Alternatives considered**:
  - A single `gradient` object type was rejected. It would need a new type in Go, in
    `models.schema.json` and in the admin field components.
  - Per-surface gradient keys (header, buttons, cards) were rejected as too many knobs. Two
    end colours (background and primary) cover every surface the user chose.

## R2. Default fonts: IBM Plex Sans and IBM Plex Sans Arabic, bundled

- **Finding**:
  - Debian 13 has no IBM Plex package (`apt-cache policy fonts-ibm-plex` shows no candidate).
    The ISO's only font package is `fonts-noto-core`.
  - IBM publishes Plex under the SIL OFL 1.1 (github.com/IBM/plex), with TTF and WOFF2 files
    for Sans and Sans Arabic.
- **Decision**: Commit the font files to the repo with their `LICENSE.txt` (OFL):
  - **Qt apps**: TTF in `qt-look/fonts/`, compiled into the shared look module as resources
    (R4). Weights 400, 500, 600 and 700 for both families, about 1.2 MB per binary.
  - **Admin**: WOFF2 in `admin/static/fonts/` with `@font-face` and `font-display: swap`. The
    browser only fetches the weights a page uses.
  - **Fallback chain**: the bank's font, then Plex, then Noto (system). Arabic text uses the
    Arabic family.
- **Rationale**:
  - The user chose it.
  - It works offline.
  - Bundling avoids a package that Debian doesn't have.
  - Fonts are not counted in the admin's JS size budget, and the offline-build test only
    rejects web addresses, not local files.
- **Alternatives considered**: A Plex `.deb` from outside Debian was rejected; the
  constitution allows Debian packages only.

## R3. Gradients in Qt Quick at any angle, and radial

- **Finding**: `Rectangle.gradient` only does vertical or horizontal. `QtQuick.Shapes`
  `ShapePath.fillGradient` supports `LinearGradient` (x1, y1, x2, y2) and `RadialGradient`.
  `qml6-module-qtquick-shapes` is already in `QT_PKGS`.
- **Decision**: Add a `Gradient_fill.qml` to the shared module (R4). It is one `Shape` with a
  rectangular `ShapePath`, and has three modes:
  - `none`: a plain `Rectangle` with the solid colour;
  - `linear`: the end points come from the angle, using the CSS convention (0° = to top,
    90° = to right), so the admin preview's `linear-gradient(<angle>deg, …)` matches;
  - `radial`: centred, with a radius of half the diagonal, the same as CSS
    `radial-gradient(circle farthest-corner, …)`.

  A `radius` property supports rounded surfaces, through a rounded path or clipping.
- **Rationale**: It is exact at any angle and uses an existing module. The same maths runs in
  QML and CSS, so the previews stay faithful.
- **Alternatives considered**: Rotating an oversized `Rectangle` was rejected: it is wrong
  for radial and awkward with rounded corners.

## R4. A shared "look" module for the kiosk and the TV

- **Finding**:
  - The kiosk (`apps/ticket-reservation`) and the TV (`tv-display`) are separate CMake
    projects. `build-qt-apps.sh` mounts the whole repo, so both can reach a sibling folder.
  - Without sharing, the glass card, the gradient, the contrast helpers and 1.2 MB of fonts
    would be duplicated, and the two screens would drift apart.
- **Decision**: Add a new top-level `qt-look/` with a static QML module, URI
  `BankQueue.Look`. Each app adds it with `add_subdirectory(<path>/qt-look qt-look)` and
  links `bq_lookplugin`. It contains:
  - `Look.js`: a pure library with `luminance`, `contrast`, `mix`, `with_alpha`,
    `pick_text(bg, a, b)`, `glass_fill(theme)`, `glass_border(theme)` and
    `gradient_points(angle, w, h)`;
  - `Gradient_fill.qml` (R3);
  - `Glass_card.qml`: a translucent fill, a thin border, a top highlight, an optional
    accent edge and an optional glow (R5, R6);
  - `Glow.qml`: a wrapper around MultiEffect that turns itself off on the software
    renderer (R6);
  - fonts as resources, plus a small C++ `look_fonts::load_defaults()` that registers them
    and returns the Latin and Arabic family names.
- **Rationale**: One implementation of the look rules (contracts/look-rendering.md) for both
  screens, with fonts stored once.
- **Alternatives considered**: Copying the files into both apps was rejected because of
  drift and the double font size. A shared C++ library for the theme parsing was rejected
  too: each app already turns settings into a map (`kiosk_model::theme()`, `tv.settings`),
  so only QML/JS is shared.

## R5. Glass that works on light and dark palettes

- **Finding**: Glass usually means white at low alpha over a dark background, which
  disappears on white. The user's BNA palette is light (white background).
- **Decision**: Every value is derived from the bank's own colours (contracts/look-rendering.md
  §2):
  - fill = `surface` at alpha 0.62 (0.92 when `theme.glass` is off, so it is close to the
    solid surface as today);
  - border = `text` at alpha 0.16, which is dark on light themes and light on dark themes;
  - top highlight = a 1 px line in `text_on_primary` at alpha 0.10 on dark backgrounds only;
  - shadow = black at alpha 0.35 on dark, 0.12 on light.

  "Light" means background luminance above 0.5. Text drawn on a card uses `theme.text`, and
  the contrast is checked against the card blended over the background (R8).
- **Rationale**: It stays visible and readable on both, and every colour comes from the
  bank's theme, so it stays client-agnostic.
- **Alternatives considered**: Backdrop blur ("frosted glass") was rejected. It needs a
  ShaderEffectSource of the background on every frame, which is too costly on branch
  hardware, and the static background makes it barely visible anyway.

## R6. Shadows and glow: MultiEffect, off on the software renderer

- **Finding**:
  - `QtQuick.Effects.MultiEffect` (Qt ≥ 6.5) does shadow, blur and colourization in one
    pass. Debian 13 has `qml6-module-qtquick-effects` 6.8.2, already in the build image.
  - It is a shader effect, which the `software` scene-graph backend can't run, and which
    could warn in offscreen tests.
- **Decision**:
  - Add `qml6-module-qtquick-effects` to `QT_PKGS` in `build-iso.sh`.
  - `Glow.qml` sets `enabled` and `visible` only when
    `GraphicsInfo.api !== GraphicsInfo.Software`. Otherwise it shows the source alone, so the
    look degrades to flat glass.
  - Effects are limited to the current-call card (glow pulse), the kiosk's primary buttons
    and the TV header (soft shadow). The QML tests check that no warning is printed.
- **Rationale**: It is the right Qt tool, fits the performance budget, and keeps the tests
  quiet.
- **Alternatives considered**: Pre-blurred 9-patch PNG shadows were rejected: they are fixed
  in colour and an extra asset pipeline.

## R7. TV: the whole bank look, assets and fonts

- **Finding**:
  - The TV reads only `display.primary_color` and `display.accent_color` (`qml/Main.qml:11-12`)
    and derives everything else with `Qt.darker`/`Qt.lighter`.
  - `tv.settings` already holds the effective settings, `theme.*` included, with defaults
    from the embedded contract.
  - `ad_cache` (`src/adcache.*`) is a generic sha256-verified file cache keyed by
    `{sha256, url}`.
  - The kiosk loads bank fonts with `QFontDatabase::addApplicationFont`
    (`kiosk_view::load_fonts`).
- **Decision**:
  - **Theme**: `Main.qml` builds one `theme` object from `tv.settings`. Each `theme.*` key
    falls back to the deprecated `display.*_color` key, then to the default. Components take
    `theme` instead of `primary`/`accent`.
  - **Assets**: a second `ad_cache` instance, in a `brand/` sub-folder, fetches the logo,
    the background and the fonts listed in `/live` `assets` (`/assets/{id}/file`). It is a
    separate instance so that the ads' `retain()` never deletes brand files.
  - **New properties on `tv_app`**: `logo_url`, `background_url`, `font_latin`,
    `font_arabic`. The fonts are loaded once per sha, as the kiosk does. Without bank fonts,
    the default families from `look_fonts` are used.
  - `I18nLabel` picks the Arabic family for Arabic text.
- **Rationale**: It reuses tested code and closes the "TV ignores the brand" gap that the
  admin preview already shows.

## R8. Proving the contrast (SC-001)

- **Decision**:
  - **Unit test**: `tst_look` in `qt-look/tests` runs `Look.js` through `QJSEngine`, so it
    needs no window. It checks `contrast()` against WCAG reference pairs, `pick_text()`,
    and `gradient_points()` at 0°, 90°, 135° and 180°.
  - **Contrast sweep**: a sweep over three reference palettes (default, BNA light, BNA dark
    gradient) checks every text/background pair the rendering rules produce
    (contracts/look-rendering.md §4): ≥ 4.5 for body text, ≥ 3 for large text. Glass is
    blended over the gradient's darkest and lightest ends.
  - **Screenshots**: kiosk (`BQ_SCREENSHOT_*`) and TV (`BQ_SCREENSHOT`) for each palette,
    as the visual check.
- **Rationale**: The checks are deterministic, offscreen, and run in ctest.

## R9. TV QML tests

- **Finding**: The TV has 8 C++ unit tests and no QML test. `Main.qml` needs the `tv`
  context object (`tv_app`).
- **Decision**: Add `tst_qml_pages` to the TV, modelled on the kiosk's.
  - It builds `tv_app` with a config pointing to an unreachable server and a temporary
    data folder seeded with `tests/fixtures/live.json` (`statestore` loads it at start).
  - It loads `BankQueue.Tv/Main` with `failOnWarning(QRegularExpression(".*"))`, for each
    `display.layout` and for the three palettes.
  - It finds the panels by `objectName` and checks that none overlap and all fit inside the
    window at 1920×1080 and 1280×720 (FR-022).
- **Rationale**: It is the same pattern as the kiosk and catches QML errors and layout
  breaks without a server.

## R10. Admin: show only what a role can use (US4)

- **Finding**:
  - `ROUTES` lets `ADMINS` open `/branding` (`admin/src/lib/auth/permissions.ts:59`),
    although only superadmin has `branding.edit`.
  - `groups_of` lists every group; `SettingsForm` and `SettingRow` render locked rows with a
    "🔒 Superadmin only" badge.
  - The displays page does the same for overrides.
- **Decision**: Add one helper, `visible_setting(role, def)`, in `permissions.ts`:
  - when the role can edit settings (bank_admin and up): `can_edit_setting(role, def)`;
  - otherwise (read-only roles): `rank(def.edit_role ?? 'bank_admin') <= rank('bank_admin')`.

  Its users:
  - `/branding` roles become `['superadmin']`;
  - `groups_of(defs, role)` drops groups with no visible setting;
  - `SettingsForm` filters its rows through `visible_setting`;
  - the lock badge and its text are removed;
  - the displays overrides filter the same way;
  - Profile import shows the look part only to the superadmin.
- **Rationale**: There is one rule, it can be unit tested, and it matches FR-040 and FR-041.

## R11. Admin: look, icons and statistics (US5)

- **Finding**:
  - The admin uses plain CSS with tokens in `src/app.css`, hand-written SVG charts, and only
    `openapi-fetch` at run time.
  - The first page has a 300 kB gzip budget (`scripts/check-size.mjs`).
  - The stats duration bug: `is_duration_metric` checks `endsWith('Sec')` while the keys
    are now `*_sec` (`src/lib/stats/query.ts:20`, and `src/routes/stats/+page.svelte:271`).
- **Decision**:
  - **The bank's look for the whole admin** (user decision, replacing 002 R18). The
    existing `:root` tokens (`--bg`, `--surface`, `--text`, `--primary`, `--danger`…) keep
    their names but take their values from the bank's global theme, applied as CSS
    variables on `<html>` by a new `lib/look/bank_look.svelte.ts`:
    - `--bg` is the gradient from `look.ts`;
    - `--surface` is the glass fill and `--border` the glass border (the R5 rules);
    - `--text-muted` is `text` at 70 %;
    - `--primary` and `--on-primary` come from the theme;
    - the status colours come from `success`, `warning` and `danger`;
    - chart series use `primary`, then `accent`, then mixes of the two.
  - **Source**:
    - the effective global settings (`GET /settings?scope=global`, the `theme` and `brand`
      groups), read after sign-in and again on each `settings` event from `/events`;
    - the logo and fonts through the existing `lib/branding/fonts.ts` (FontFace), with Plex
      as the fallback;
    - the last look is kept in `localStorage` (`bq.admin.look`) for the sign-in page;
    - if a role can't read global settings (the agent), `/live?client=dashboard` settings
      are used instead. Which one works is checked during implementation.
  - **Readability**: the admin has small text (tables, forms), so every pair uses the body
    threshold of 4.5:1. `pick_text()` replaces `--text-muted` with `--text` when muted text
    would fail. Inputs keep a solid surface (glass alpha 1.0) for legibility.
  - **As built** (`admin/src/lib/look/tokens.ts`): muted text fades only as far as it stays at
    4.5:1 (70, 80, 90 %, then `text`). Links, status texts and chart lines that would be too
    faint move towards `text` just enough, and button fills deepen until `text_on_primary`
    reaches 4.5:1, so each colour keeps its hue. A chart colour too close to one already used
    is skipped (a bank's primary and accent can be two near greens).
  - **Icons**: one `Icon.svelte` with about 16 inline SVG paths taken from Lucide (ISC
    licence, noted in `admin/static/LICENSES.md`), with no dependency.
  - **Statistics**:
    - fix the duration check (`/_sec$/`) in one shared helper used by the page;
    - headline cards show the value, an icon and the change against the previous period
      (`previous_period(p)` in `query.ts`: the same number of days just before), fetched in
      parallel with the current period;
    - `LineChart` becomes an area chart with up to two series, a hover crosshair and a
      tooltip;
    - a new `DonutChart.svelte` shows each service's share;
    - export moves into the page toolbar.
  - **Previews**: `TvPreview` and `KioskPreview` read the new keys, and use CSS gradients and
    `backdrop-filter`-free glass, following the same rules as R5.
- **Rationale**: It adds no new runtime dependency, stays within budget, and keeps the
  existing test hooks (labels and roles).
