# Look rendering rules (kiosk, TV, admin previews)

These rules apply to the kiosk, the TV, and the admin's kiosk and TV previews. They are written once in `qt-look/Look.js` for the Qt apps and in `admin/src/lib/preview/look.ts` for the previews. Inputs are the effective theme from data-model.md §2.

## 1. Fills

| Surface | `gradient = none` | `linear` | `radial` |
|---|---|---|---|
| Page background | `background` | `background` → `background_end` at `gradient_angle` | `background` (centre) → `background_end` (corners) |
| Primary surfaces: kiosk header, OK, the selected language, category buttons; TV header strip, current-call card when not highlighted | `primary` | `primary` → `primary_end`, same angle | `primary` → `primary_end` |
| Highlighted current call (TV) | `accent` | `accent` (solid; the glow carries the effect) | the same |

Additional rules:
- A bank background image (`brand.background`) covers the page background. The gradient shows while the image loads, or when it fails.
- Linear gradient geometry follows CSS, with the angle θ in degrees:
  - 0 means "to top", 90 means "to right";
  - for a box of size w×h, the gradient line runs through the centre with direction (sin θ, −cos θ);
  - its half-length is `(|w·sin θ| + |h·cos θ|) / 2`.
- Radial: a circle at the centre whose radius is half the diagonal ("farthest-corner").

## 2. Glass card

| Part | `glass = true` | `glass = false` |
|---|---|---|
| Fill | `surface` at alpha 0.62 | `surface` at alpha 1.0 |
| Border, 1 px (2 px on the TV) | `text` at alpha 0.16 | `text` at alpha 0.10 |
| Top highlight, 1 px | `text_on_primary` at alpha 0.10, dark themes only | none |
| Shadow (where effects run) | black at alpha 0.35 (dark) or 0.12 (light), blur 24 px, y offset 6 px | the same |
| Accent edge (optional) | 4 px on the start side (mirrored in RTL), in the given colour (service colour or `accent`) | the same |
| Corner radius | kiosk 18 px (at 1080p), TV 20 px | the same |

`is_light` = luminance(`background`) > 0.5.

## 3. Text colours

| Text on | Colour |
|---|---|
| page background, glass card | `text` |
| primary surface (with or without gradient) | `text_on_primary` |
| accent (selected language, highlighted call, OK if accent) | `text_on_accent` |
| danger (offline strip) | `text_on_danger` |
| status text on the page (printing failed) | `danger`, as today |

A text colour is never derived from `accent` or `primary` laid on the page. This replaces the TV's "Derniers appels" in accent and the ticket number in primary on accent.

The ticket number on the kiosk result page and the TV's large numbers may use `accent` on the page or card only when that pair passes 3:1. Otherwise they use `text`. The check is `Look.pick_text(bg, accent, text)`.

## 4. Contrast pairs that must pass (SC-001)

The pairs are checked with the glass fill composited over both ends of the background gradient. Body text needs at least 4.5:1, and large text at least 3:1 (kiosk ≥ 32 px, TV ≥ 48 px at 1080p, or bold ≥ 24 px / 36 px).

1. `text` / background (both ends)
2. `text` / glass over background (both ends)
3. `text_on_primary` / `primary`, and `primary_end` when there is a gradient. This pair is **large**: text on a primary surface (headers, buttons, category choices, the current-call card) is always bold and at least the large size, so it needs 3:1. Banks' brand greens and reds often sit between 3:1 and 4.5:1 with white text.
4. `text_on_accent` / `accent`
5. `text_on_danger` / `danger`. **Large**: the offline strip text is always bold and large.
6. `danger` / background, both ends: the kiosk's printing-failed line. **Large**: always bold and large. With the contract's neutral defaults these two pairs are 4.23 and 3.86, so they can't be body text.
7. the ticket number colour (§3) / its background (large)

The admin Look page warns on pairs 1, 3, 4 and 5 using the end colours too (`admin/src/lib/branding/contrast.ts`).

## 5. Fonts

1. The bank's font (`brand.font_latin`, `brand.font_arabic`) once loaded and verified.
2. Otherwise the bundled IBM Plex Sans and IBM Plex Sans Arabic, at weights 400, 500, 600 and 700.
3. Otherwise the system font (Noto). An empty or monospace family is never used.

Arabic text (`lang = ar`, or a string in Arabic script) uses the Arabic family.

## 6. Motion

| Where | What | Duration |
|---|---|---|
| TV current call, on highlight | glow pulse (MultiEffect shadow colour = `accent`, blur 0.6 → 1.0) + existing scale 1.03 | for the highlight time |
| TV ticker | existing scroll | — |
| Kiosk primary buttons | press: scale 0.97, 120 ms | — |
| Page changes (kiosk) | fade 150 ms | — |

Nothing else animates. Effects are off on the software renderer (research R6).
