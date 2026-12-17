# Data model: Look refresh (004)

## 1. New theme settings (`contracts/settings.json`, group `theme`)

All of them share the fields of `theme.primary`:
- `"scopes": ["global", "branch"]`
- `"audience": ["dashboard", "display", "kiosk", "counter"]`
- `"group": "theme"`
- `"edit_role": "superadmin"`
- a `label`, plus an optional `description`, in fr, en and ar.

They go right after `theme.danger`, in the order below.

| Key | Type | Default | Constraints | Meaning |
|---|---|---|---|---|
| `theme.gradient` | enum | `none` | options `none`, `linear`, `radial` | How the backgrounds and primary surfaces are filled |
| `theme.gradient_angle` | integer | `135` | min 0, max 359 (no `unit`: the schema has no degrees unit; the label says "°") | Direction of a linear gradient, CSS convention: 0 = towards the top, 90 = towards the right |
| `theme.background_end` | color | `#061E48` (= default `theme.background`) | `#RRGGBB` | Second colour of the background gradient |
| `theme.primary_end` | color | `#0B3D91` (= default `theme.primary`) | `#RRGGBB` | Second colour of the primary-surface gradient |
| `theme.glass` | boolean | `true` | | Translucent cards (on) or solid surfaces (off) |
| `theme.text_on_danger` | color | `#FFFFFF` | `#RRGGBB` | Text on the danger colour (offline strip, error badges) |

Labels:

| Key | fr | en | ar |
|---|---|---|---|
| `theme.gradient` | Dégradé | Gradient | التدرج اللوني |
| options | Aucun / Linéaire / Radial | None / Linear / Radial | بدون / خطي / دائري |
| `theme.gradient_angle` | Angle du dégradé (°) | Gradient angle (°) | زاوية التدرج (°) |
| `theme.background_end` | Fond : seconde couleur | Background: second colour | الخلفية: اللون الثاني |
| `theme.primary_end` | Couleur principale : seconde couleur | Primary: second colour | اللون الرئيسي: اللون الثاني |
| `theme.glass` | Cartes en verre | Glass cards | بطاقات زجاجية |
| `theme.text_on_danger` | Texte sur couleur d'alerte | Text on danger colour | النص على لون التنبيه |

Rules:
- With `theme.gradient = none`, `*_end` are ignored. With the defaults, no screen shows a gradient (FR-003).
- `theme.gradient_angle` is ignored for `none` and `radial`.
- An app that doesn't know a key ignores it. Old apps keep working.
- Changed descriptions: `brand.font_latin` and `brand.font_arabic` now say "Empty = IBM Plex Sans (Arabic), included with the apps." in fr, en and ar.

## 2. Effective theme as the screens see it

The kiosk's `kiosk_model::theme()` (C++) and the TV's `theme` object (QML, built from `tv.settings`) both expose:

```
primary, primary_end, accent, background, background_end, surface,
text, text_on_primary, text_on_accent, text_on_danger,
success, warning, danger,                      // colours
gradient: "none" | "linear" | "radial",
gradient_angle: int,
glass: bool,
is_light: bool          // derived: luminance(background) > 0.5
```

Defaults come from the embedded contract when a value is missing or invalid. For the TV only, `primary` and `accent` fall back first to the deprecated `display.primary_color` and `display.accent_color`.

## 3. TV application state (new properties on `tv_app`)

| Property | Type | Source |
|---|---|---|
| `logo_url` | url | `brand.logo_mono`, else `brand.logo` (as the admin's TV preview) → `/live.assets[id].sha256` → brand cache file; empty until verified |
| `background_url` | url | `brand.background`, the same way |
| `font_latin` | string | family of `brand.font_latin` once loaded, else the default Plex family |
| `font_arabic` | string | family of `brand.font_arabic`, else the default Plex Arabic family |

The brand cache is a separate `ad_cache` in `<cache_dir>/brand`, with `retain()` limited to the brand assets.

## 4. Admin: visibility

`visible_setting(role, def)`:

| Role | Shown when |
|---|---|
| superadmin | always |
| bank_admin | `can_edit_setting(role, def)`, i.e. `rank(def.edit_role ?? bank_admin) <= rank(role)` |
| branch_manager, viewer (read-only) | `rank(def.edit_role ?? bank_admin) <= rank(bank_admin)` |

- A settings group is listed only if it has at least one visible setting.
- `/branding` is open to `superadmin` only.

## 5. Admin: statistics period comparison

`previous_period({from, to})` returns `{from: from − n days, to: from − 1 day}`, where `n` is the number of days in the period (both ends included).

Change shown on a headline card:
- `(current − previous) / previous`, rounded to a whole percent;
- `—` when `previous` is 0 or missing.

For waits and service times, a decrease is shown as good (green) and an increase as bad.
