// The look rules of specs/004-look-refresh/contracts/look-rendering.md for the browser: the
// admin's own bank look and its kiosk/TV previews. Same rules and same results as
// qt-look/Look.js (the kiosk and the TV); tests/unit/look.test.ts uses the same reference
// values as qt-look/tests/tst_look.cpp. Colours are '#RRGGBB'; translucent ones are CSS
// 'rgba(…)' here (Qt's '#AARRGGBB' has no CSS equivalent).

export interface theme_t {
  primary: string;
  primary_end: string;
  accent: string;
  background: string;
  background_end: string;
  surface: string;
  text: string;
  text_on_primary: string;
  text_on_accent: string;
  text_on_danger: string;
  success: string;
  warning: string;
  danger: string;
  gradient: 'none' | 'linear' | 'radial';
  gradient_angle: number;
  glass: boolean;
  is_light: boolean;
}

const COLOR_KEYS = [
  'primary', 'primary_end', 'accent', 'background', 'background_end', 'surface', 'text',
  'text_on_primary', 'text_on_accent', 'text_on_danger', 'success', 'warning', 'danger',
] as const;
type color_key = (typeof COLOR_KEYS)[number];
const GRADIENTS = ['none', 'linear', 'radial'] as const;

/**
 * The contract's neutral theme (contracts/settings.json defaults), used when a value is
 * missing or invalid. tests/unit/look.test.ts checks it against the contract.
 */
export const NEUTRAL: Readonly<Record<string, unknown>> = {
  'theme.primary': '#0B3D91',
  'theme.primary_end': '#0B3D91',
  'theme.accent': '#F2A900',
  'theme.background': '#061E48',
  'theme.background_end': '#061E48',
  'theme.surface': '#0E2F66',
  'theme.text': '#FFFFFF',
  'theme.text_on_primary': '#FFFFFF',
  'theme.text_on_accent': '#1A1A1A',
  'theme.text_on_danger': '#FFFFFF',
  'theme.success': '#2E7D32',
  'theme.warning': '#F9A825',
  'theme.danger': '#E53935',
  'theme.gradient': 'none',
  'theme.gradient_angle': 135,
  'theme.glass': true,
};

// ---------------------------------------------------------------- colours

interface rgba {
  r: number;
  g: number;
  b: number;
  a: number;
}

export const is_color = (v: unknown): v is string => typeof v === 'string' && /^#[0-9A-Fa-f]{6}$/.test(v);

function parse(c: string): rgba {
  const m = /^#([0-9A-Fa-f]{6})$/.exec(c);
  if (!m) return { r: 0, g: 0, b: 0, a: 0 };
  const h = m[1]!;
  return { r: parseInt(h.slice(0, 2), 16), g: parseInt(h.slice(2, 4), 16), b: parseInt(h.slice(4, 6), 16), a: 1 };
}

const hex2 = (v: number) => Math.max(0, Math.min(255, Math.round(v))).toString(16).toUpperCase().padStart(2, '0');
const to_hex = (p: rgba) => `#${hex2(p.r)}${hex2(p.g)}${hex2(p.b)}`;

/** WCAG relative luminance, 0 to 1. */
export function luminance(c: string): number {
  const p = parse(c);
  const lin = (v: number) => ((v /= 255) <= 0.03928 ? v / 12.92 : Math.pow((v + 0.055) / 1.055, 2.4));
  return 0.2126 * lin(p.r) + 0.7152 * lin(p.g) + 0.0722 * lin(p.b);
}

/** WCAG contrast ratio, 1 to 21. */
export function contrast(a: string, b: string): number {
  const la = luminance(a);
  const lb = luminance(b);
  return (Math.max(la, lb) + 0.05) / (Math.min(la, lb) + 0.05);
}

/** t of a and (1 - t) of b. */
export function mix(a: string, b: string, t: number): string {
  const p = parse(a);
  const q = parse(b);
  return to_hex({ r: p.r * t + q.r * (1 - t), g: p.g * t + q.g * (1 - t), b: p.b * t + q.b * (1 - t), a: 1 });
}

/** CSS colour with an alpha ('#RRGGBB' when opaque). */
export function with_alpha(c: string, alpha: number): string {
  if (alpha >= 1) return c.toUpperCase();
  const p = parse(c);
  return `rgba(${p.r}, ${p.g}, ${p.b}, ${Math.round(alpha * 255) / 255})`;
}

/** What the eye sees: c at alpha over an opaque background. */
export function over(c: string, alpha: number, bg: string): string {
  return mix(c, bg, Math.round(alpha * 255) / 255);
}

export const is_light = (bg: string): boolean => luminance(bg) > 0.5;

/** preferred when it reaches `min` contrast on bg, otherwise fallback. */
export function pick_text(bg: string, preferred: string, fallback: string, min = 4.5): string {
  return contrast(preferred, bg) >= min ? preferred.toUpperCase() : fallback.toUpperCase();
}

/**
 * A large number's colour on a surface (look-rendering §3): the accent when it reaches 3:1 on
 * every colour of the surface (both ends of a gradient), otherwise `fallback`.
 */
export function number_color(accent: string, surfaces: readonly string[], fallback: string): string {
  return surfaces.every((bg) => contrast(accent, bg) >= 3) ? accent.toUpperCase() : fallback.toUpperCase();
}

// ---------------------------------------------------------------- theme

/** The effective theme (data-model §2) from a setting getter; NEUTRAL for missing or bad values. */
export function theme_from(value: (key: string) => unknown, defaults: Readonly<Record<string, unknown>> = NEUTRAL): theme_t {
  const pick = <T>(key: string, ok: (v: unknown) => v is T): T | undefined => {
    const v = value(key);
    if (ok(v)) return v;
    const d = defaults[key];
    return ok(d) ? d : undefined;
  };
  const colors = {} as Record<color_key, string>;
  for (const k of COLOR_KEYS) colors[k] = (pick(`theme.${k}`, is_color) ?? '').toUpperCase();
  colors.primary_end ||= colors.primary;
  colors.background_end ||= colors.background;
  colors.surface ||= colors.background;
  colors.text_on_primary ||= colors.text;
  colors.text_on_accent ||= colors.text;
  colors.text_on_danger ||= colors.text_on_primary;
  const gradient = pick('theme.gradient', (v): v is theme_t['gradient'] => GRADIENTS.includes(v as never)) ?? 'none';
  const angle = pick('theme.gradient_angle', (v): v is number => Number.isInteger(v) && (v as number) >= 0 && (v as number) <= 359) ?? 0;
  const glass = pick('theme.glass', (v): v is boolean => typeof v === 'boolean') ?? true;
  return { ...colors, gradient, gradient_angle: angle, glass, is_light: is_light(colors.background) };
}

// ---------------------------------------------------------------- glass (§2) and gradients (§1)

export const GLASS_ALPHA = 0.62;
export const glass_alpha = (t: theme_t): number => (t.glass ? GLASS_ALPHA : 1);
export const glass_fill = (t: theme_t): string => with_alpha(t.surface, glass_alpha(t));
export const glass_border = (t: theme_t): string => with_alpha(t.text, t.glass ? 0.16 : 0.1);
export const glass_highlight = (t: theme_t): string => (t.glass && !t.is_light ? with_alpha(t.text_on_primary, 0.1) : 'transparent');
export const shadow_color = (t: theme_t): string => with_alpha('#000000', t.is_light ? 0.12 : 0.35);

/** CSS fill of a surface: a colour, or a gradient from `from` to `to` (look-rendering §1). */
export function css_fill(t: theme_t, from: string, to: string): string {
  if (t.gradient === 'linear') return `linear-gradient(${t.gradient_angle}deg, ${from}, ${to})`;
  if (t.gradient === 'radial') return `radial-gradient(circle farthest-corner, ${from}, ${to})`;
  return from;
}
export const css_background = (t: theme_t): string => css_fill(t, t.background, t.background_end);
export const css_primary = (t: theme_t): string => css_fill(t, t.primary, t.primary_end);

/** The background colours behind text: one, or both ends of the gradient. */
export const background_ends = (t: theme_t): string[] => (t.gradient === 'none' ? [t.background] : [t.background, t.background_end]);

// ---------------------------------------------------------------- contrast (§4)

export interface pair_t {
  name: string;
  fg: string;
  bg: string;
  /** needs 3:1 instead of 4.5:1 */
  large: boolean;
}

/** Every text/background pair the rules produce (look-rendering §4). */
export function contrast_pairs(t: theme_t): pair_t[] {
  const out: pair_t[] = [];
  const number = number_color(t.accent, background_ends(t), t.text);
  for (const bg of background_ends(t)) {
    out.push({ name: 'text / background', fg: t.text, bg, large: false });
    out.push({ name: 'text / glass', fg: t.text, bg: over(t.surface, glass_alpha(t), bg), large: false });
    out.push({ name: 'danger / background', fg: t.danger, bg, large: true });
    out.push({ name: 'number / background', fg: number, bg, large: true });
  }
  out.push({ name: 'text_on_primary / primary', fg: t.text_on_primary, bg: t.primary, large: true });
  if (t.gradient !== 'none') out.push({ name: 'text_on_primary / primary_end', fg: t.text_on_primary, bg: t.primary_end, large: true });
  out.push({ name: 'text_on_accent / accent', fg: t.text_on_accent, bg: t.accent, large: false });
  out.push({ name: 'text_on_danger / danger', fg: t.text_on_danger, bg: t.danger, large: true });
  return out;
}

/** The colours of the primary surface: one, or both ends of the gradient. */
export const primary_ends = (t: theme_t): string[] => (t.gradient === 'none' ? [t.primary] : [t.primary, t.primary_end]);

/** The CSS custom properties a preview or the admin itself draws with. */
export function css_vars(t: theme_t, prefix = '--p-'): Record<string, string> {
  return {
    [`${prefix}primary`]: t.primary,
    [`${prefix}primary-fill`]: css_primary(t),
    [`${prefix}accent`]: t.accent,
    [`${prefix}bg`]: t.background,
    [`${prefix}bg-fill`]: css_background(t),
    [`${prefix}surface`]: t.surface,
    [`${prefix}glass`]: glass_fill(t),
    [`${prefix}glass-border`]: glass_border(t),
    [`${prefix}glass-highlight`]: glass_highlight(t),
    [`${prefix}shadow`]: shadow_color(t),
    [`${prefix}text`]: t.text,
    [`${prefix}on-primary`]: t.text_on_primary,
    [`${prefix}on-accent`]: t.text_on_accent,
    [`${prefix}on-danger`]: t.text_on_danger,
    [`${prefix}danger`]: t.danger,
    [`${prefix}success`]: t.success,
    [`${prefix}warning`]: t.warning,
    [`${prefix}number-on-primary`]: number_color(t.accent, primary_ends(t), t.text_on_primary),
    [`${prefix}number-on-bg`]: number_color(t.accent, background_ends(t), t.text),
  };
}

/** css_vars as an inline `style` string, followed by `extra` declarations. */
export const css_style = (t: theme_t, extra: readonly string[] = []): string =>
  [...Object.entries(css_vars(t)).map(([k, v]) => `${k}:${v}`), ...extra.filter(Boolean)].join(';');
