# Quickstart: check the look refresh

## Prerequisites

- Qt 6.8 with `qt6-base-dev`, `qt6-declarative-dev` and the QtQuick Effects and Shapes modules; CMake ≥ 3.16. Node ≥ 22 for the admin.
- `dev/go-api.sh up HEAD`, which builds the API from this branch so that it knows the new theme keys. Logins: `super`/`demo` (look), `admin`/`demo`, `manager`/`demo`, `viewer`/`demo`.

## Automated

```bash
dev/check-all.sh            # go, admin (type check, unit, size budget, e2e), tv, kiosk
ctest --test-dir qt-look/build   # if built on its own: Look.js maths and the contrast sweep
```

Expected results:
- `tst_look`: the WCAG reference pairs, `gradient_points` at 0/90/135/180°, and every pair of contracts/look-rendering.md §4 passing for the three reference palettes below.
- TV `tst_qml_pages`: every layout loads with no QML warning, and no panel overlaps or leaves the window at 1920×1080 and 1280×720.
- Kiosk `tst_qml_pages`: as before, plus glass and gradient on and off.
- Admin unit tests: `visible_setting` for each role, `groups_of` with roles, `previous_period`, duration formatting of `*_sec`.
- Admin e2e: as `admin`, no Look menu entry, no brand or theme group, no lock badge; as `super`, all of them.

## Reference palettes (set with PATCH /settings as `super`, global scope)

| Palette | Values |
|---|---|
| Default | reset every `theme.*` key |
| BNA light | background `#FFFFFF`, surface `#EDF2EA`, primary `#4C8C1E`, accent `#3E7A17`, text `#404041`, text_on_primary `#FFFFFF`, text_on_accent `#FFFFFF`, danger `#C62828` |
| BNA dark gradient | gradient `linear`, angle `135`, background `#06210F` → background_end `#0D3B1C`, surface `#123D22`, primary `#3E7A17` → primary_end `#2A5E10`, accent `#8BD45E`, text `#F2F7EF`, text_on_primary `#FFFFFF`, text_on_accent `#0B1F0F`, danger `#F47C80`, text_on_danger `#1A0505` |

## Screenshots per palette

```bash
# kiosk (see apps/ticket-reservation/README.md)
BQ_KIOSK_LANG=fr BQ_SCREENSHOT_START=/tmp/k-fr.png QT_QPA_PLATFORM=offscreen apps/ticket-reservation/build/ticket-reservation
BQ_AUTO_SERVICE=A BQ_SCREENSHOT=/tmp/k-result.png QT_QPA_PLATFORM=offscreen apps/ticket-reservation/build/ticket-reservation
# TV
QT_QPA_PLATFORM=offscreen BQ_AUDIO=null BQ_SCREENSHOT=/tmp/tv.png BQ_QUIT_AFTER_SCREENSHOT=1 \
  tv-display/build/bq-tv --config <tv.conf with url=http://127.0.0.1:8080, branch_id=1>
```

Expected results:
- Every text is readable. The "recent calls" heading is in the text colour.
- Glass cards are visible on the light palette too.
- The gradient angle matches the admin preview.
- Arabic is mirrored and uses Plex Arabic or the bank's font.

Take one TV picture while a ticket is called (call one from `/agent` as `agent1`): the current-call card glows.

## By hand

1. As `super`, open Look. Change the gradient, the angle and glass, and watch the previews. Save: the kiosk and the TV follow within 5 s.
2. As `admin`: no Look entry in the menu, and `/branding` shows "not allowed". The settings list has no brand or theme group, and the Ticket page has no ticket-logo row.
3. As `viewer`: the settings pages show values read-only, with the banner, and no vendor-only settings.
4. As `manager`, open Statistics → last 7 days:
   - each headline card shows a change against the previous 7 days;
   - times read as "4 min 12 s";
   - hovering over the chart shows the day's values;
   - export works from the toolbar.
5. Set the BNA palette and logo as `super`. Every admin page then shows:
   - the BNA logo and name in the header;
   - green and grey on the menu, the buttons, the cards and the charts;
   - readable tables and forms.

   Change a colour in another tab: the open admin follows within 5 s. Sign out: the
   sign-in page keeps the BNA look.
6. Unplug the network (or run the browser offline): the admin's fonts and icons still show.

## Installed machine

```bash
PATH=<shim with podman → docker>:$PATH ./build-qt-apps.sh
```

Then, in a `debian:13.8` container with only `QT_PKGS` and `runtime-packages.txt` installed, run the kiosk and the TV offscreen. Neither may report a missing QML module (`QtQuick.Effects`, `QtQuick.Shapes`).
