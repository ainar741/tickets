// The bank's theme as the admin's own CSS variables (004 research R11): the dark-glass rules of
// the kiosk and the TV (lib/preview/look.ts), with the body threshold for every text because the
// admin has small text everywhere. A bank colour that would be too faint as text or as a line is
// moved towards the text colour just enough to be read, so it keeps its hue. Pure functions;
// bank_look.svelte.ts reads the settings and applies the result.
import {
  background_ends, contrast, css_background, css_fill, glass_alpha, glass_border, glass_fill, glass_highlight,
  luminance, mix, over, shadow_color, with_alpha, type theme_t,
} from '$lib/preview/look';

const BODY = 4.5;
const GRAPHIC = 3;
/** Hover rows, table heads and chips: the text colour at this alpha over the card. */
const TINT_ALPHA = 0.06;

/** What cards look like over the page, plus the solid surface (dialogs, menus). */
export function card_surfaces(t: theme_t): string[] {
  return [...new Set([...background_ends(t).map((bg) => over(t.surface, glass_alpha(t), bg)), t.surface])];
}

const field_color = (t: theme_t): string => mix(t.surface, t.background, 0.5);

/** Every colour small text can sit on. */
export function text_surfaces(t: theme_t): string[] {
  const cards = card_surfaces(t);
  return [...new Set([...background_ends(t), field_color(t), ...cards, ...cards.map((c) => over(t.text, TINT_ALPHA, c))])];
}

const reads_on = (c: string, surfaces: readonly string[], min: number) => surfaces.every((bg) => contrast(c, bg) >= min);

/** `c`, or the closest mix of it with the text colour that reaches `min` on every surface. */
function readable(c: string, surfaces: readonly string[], text: string, min: number): string {
  for (let k = 0; k < 10; k++) {
    const m = mix(text, c, k / 10);
    if (reads_on(m, surfaces, min)) return m;
  }
  return text;
}

/** The text colour faded as far as it stays readable: 70 %, up to not faded at all. */
function muted(t: theme_t, surfaces: readonly string[]): string {
  for (const a of [0.7, 0.8, 0.9]) {
    const c = mix(t.text, t.background, a);
    if (reads_on(c, surfaces, BODY)) return c;
  }
  return t.text;
}

/** A button fill on which `on` is readable: the bank's colour, deepened away from `on` if needed. */
function fill_for(fill: string, on: string): string {
  const away = luminance(on) > 0.4 ? '#000000' : '#FFFFFF';
  for (let k = 0; k <= 10; k++) {
    const m = mix(away, fill, k / 10);
    if (contrast(on, m) >= BODY) return m;
  }
  return away;
}

// ---------------------------------------------------------------- charts

function oklab(hex: string): [number, number, number] {
  const n = parseInt(hex.slice(1), 16);
  const [r, g, b] = [n >> 16, (n >> 8) & 255, n & 255].map((v) => ((v /= 255) <= 0.04045 ? v / 12.92 : ((v + 0.055) / 1.055) ** 2.4)) as [number, number, number];
  const l = Math.cbrt(0.4122214708 * r + 0.5363325363 * g + 0.0514459929 * b);
  const m = Math.cbrt(0.2119034982 * r + 0.6806995451 * g + 0.1073969566 * b);
  const s = Math.cbrt(0.0883024619 * r + 0.2817188376 * g + 0.6299787005 * b);
  return [0.2104542553 * l + 0.793617785 * m - 0.0040720468 * s, 1.9779984951 * l - 2.428592205 * m + 0.4505937099 * s, 0.0259040371 * l + 0.7827717662 * m - 0.808675766 * s];
}

/** How different two colours look (OKLab distance; 0.15 is clearly different). */
export function color_distance(a: string, b: string): number {
  const x = oklab(a);
  const y = oklab(b);
  return Math.hypot(x[0] - y[0], x[1] - y[1], x[2] - y[2]);
}

/**
 * Four chart colours from the bank's: the primary, the accent, then mixes of them with the text
 * and the surface. A colour too close to one already taken is skipped (some banks use two near
 * greens). The first two stand out from the card at 3:1, for lines; the others only fill the
 * donut, next to a legend with the numbers.
 */
export function chart_series(t: theme_t): string[] {
  const cards = card_surfaces(t);
  const mixes = [0.35, 0.55, 0.75].flatMap((k) => [mix(t.text, t.primary, k), mix(t.text, t.accent, k)]);
  const lines = [t.primary, t.accent, ...mixes, t.text].map((c) => readable(c, cards, t.text, GRAPHIC));
  const soft = [0.6, 0.45, 0.75, 0.3].flatMap((k) => [mix(t.primary, t.surface, k), mix(t.accent, t.surface, k), mix(t.text, t.surface, k)]);
  const out: string[] = [];
  const take = (pool: readonly string[], count: number, apart: number) => {
    for (const c of pool) if (out.length < count && out.every((o) => color_distance(o, c) >= apart)) out.push(c);
  };
  take(lines, 2, 0.15);
  // A soft colour must not vanish into the card either.
  const seen = [...lines, ...soft.filter((c) => cards.every((bg) => color_distance(c, bg) >= 0.1))];
  for (const apart of [0.15, 0.11, 0.08, 0]) take(seen, 4, apart);
  return out;
}

// ---------------------------------------------------------------- everything

/** The CSS custom properties of src/app.css, and `color-scheme` for the browser's own controls. */
export function admin_tokens(t: theme_t): Record<string, string> {
  const surfaces = text_surfaces(t);
  const cards = card_surfaces(t);
  const status = (c: string) => {
    const bg = mix(c, t.surface, 0.14);
    return { bg, text: readable(c, [...surfaces, bg], t.text, BODY) };
  };
  const success = status(t.success);
  const warning = status(t.warning);
  const danger = status(t.danger);
  const primary = fill_for(t.primary, t.text_on_primary);
  const primary_end = fill_for(t.primary_end, t.text_on_primary);
  const away = luminance(t.text_on_primary) > 0.4 ? '#000000' : '#FFFFFF';
  const danger_fill = fill_for(t.danger, t.text_on_danger);
  const series = chart_series(t);
  const mark = [t.primary, t.accent].find((c) => reads_on(c, [...background_ends(t), ...cards], GRAPHIC)) ?? readable(t.primary, [...background_ends(t), ...cards], t.text, GRAPHIC);
  return {
    'color-scheme': t.is_light ? 'light' : 'dark',
    '--bg': css_background(t),
    '--bg-color': t.gradient === 'none' ? t.background : t.background_end,
    '--surface': glass_fill(t),
    '--surface-solid': t.surface,
    '--surface-2': with_alpha(t.text, TINT_ALPHA),
    '--field': field_color(t),
    '--field-border': with_alpha(t.text, 0.35),
    '--border': glass_border(t),
    '--highlight': glass_highlight(t),
    '--shadow-color': shadow_color(t),
    '--text': t.text,
    '--text-muted': muted(t, surfaces),
    '--link': [t.primary, t.accent].find((c) => reads_on(c, surfaces, BODY)) ?? readable(t.primary, surfaces, t.text, BODY),
    '--mark': mark,
    '--focus': mark,
    '--primary': t.primary,
    '--primary-fill': css_fill(t, primary, primary_end),
    '--primary-hover': css_fill(t, mix(away, primary, 0.15), mix(away, primary_end, 0.15)),
    '--on-primary': t.text_on_primary,
    '--danger': danger.text,
    '--danger-bg': danger.bg,
    '--danger-fill': danger_fill,
    '--on-danger': t.text_on_danger,
    '--success': success.text,
    '--success-bg': success.bg,
    '--warning': warning.text,
    '--warning-bg': warning.bg,
    ...Object.fromEntries(series.map((c, i) => [`--series-${i + 1}`, c])),
  };
}

/** The bank's logo: the light version on a dark look, the colour one on a light look; whichever exists. */
export function pick_logo(value: (key: string) => unknown, url_of: (id: unknown) => string | null, light: boolean): string | null {
  const [first, second] = light ? ['brand.logo', 'brand.logo_mono'] : ['brand.logo_mono', 'brand.logo'];
  return url_of(value(first!)) ?? url_of(value(second!));
}

/** Font families, the bank's before the bundled ones; `html[lang=ar]` uses the Arabic stack. */
export function font_stacks(latin: string | null, arabic: string | null): Record<'--font-latin' | '--font-arabic', string> {
  const list = (...f: (string | null)[]) => f.filter(Boolean).map((x) => `"${x}"`).join(', ');
  return {
    '--font-latin': list(latin, 'IBM Plex Sans', arabic, 'IBM Plex Sans Arabic'),
    '--font-arabic': list(arabic, 'IBM Plex Sans Arabic', latin, 'IBM Plex Sans'),
  };
}
