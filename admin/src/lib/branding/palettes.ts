// Ready-made palettes of the Look page (004 FR-056): starting points for the colours, the gradient
// and the glass setting. Choosing one only fills in the form: nothing is saved, every value can
// still be changed, and what is stored are the plain `theme.*` settings. They belong to no bank
// (constitution VI): a bank's own colours are set in the form, never added here.
// tests/unit/palettes.test.ts checks that every text stays readable on each of them.
import { NEUTRAL } from '$lib/preview/look';
import { same, type scope_t } from '$lib/settings/resolve';

export interface palette_t {
  /** Its name is the text `branding.palette.<id>`. */
  id: string;
  /** Settings key → value. The second colours and the angle only come with a gradient. */
  values: Readonly<Record<string, unknown>>;
}

/** The settings that count only while a gradient is on (`depends_on` in the contract). */
const GRADIENT_KEYS = ['theme.gradient_angle', 'theme.background_end', 'theme.primary_end'];
/** Every setting a palette decides. */
export const PALETTE_KEYS: readonly string[] = Object.keys(NEUTRAL);

export const PALETTES: readonly palette_t[] = [
  { id: 'neutral', values: Object.fromEntries(Object.entries(NEUTRAL).filter(([k]) => !GRADIENT_KEYS.includes(k))) },
  {
    id: 'light',
    values: {
      'theme.gradient': 'none',
      'theme.background': '#FFFFFF',
      'theme.surface': '#EAF0F7',
      'theme.primary': '#1F5FA8',
      'theme.accent': '#0B6E79',
      'theme.text': '#1E2A38',
      'theme.text_on_primary': '#FFFFFF',
      'theme.text_on_accent': '#FFFFFF',
      'theme.text_on_danger': '#FFFFFF',
      'theme.success': '#2E7D32',
      'theme.warning': '#A85B00',
      'theme.danger': '#C62828',
      'theme.glass': true,
    },
  },
  {
    id: 'sand',
    values: {
      'theme.gradient': 'linear',
      'theme.gradient_angle': 160,
      'theme.background': '#FBF7F0',
      'theme.background_end': '#F0E6D6',
      'theme.surface': '#FFFDF9',
      'theme.primary': '#7A4B2A',
      'theme.primary_end': '#5E3719',
      'theme.accent': '#9A4A12',
      'theme.text': '#33261B',
      'theme.text_on_primary': '#FFFFFF',
      'theme.text_on_accent': '#FFFFFF',
      'theme.text_on_danger': '#FFFFFF',
      'theme.success': '#2F6F33',
      'theme.warning': '#8F5200',
      'theme.danger': '#B3261E',
      'theme.glass': true,
    },
  },
  {
    id: 'graphite',
    values: {
      'theme.gradient': 'linear',
      'theme.gradient_angle': 135,
      'theme.background': '#14171C',
      'theme.background_end': '#262C35',
      'theme.surface': '#2B323D',
      'theme.primary': '#3B4658',
      'theme.primary_end': '#2A3342',
      'theme.accent': '#6FB7FF',
      'theme.text': '#F3F5F8',
      'theme.text_on_primary': '#FFFFFF',
      'theme.text_on_accent': '#0B1A2A',
      'theme.text_on_danger': '#1A0505',
      'theme.success': '#7CCB80',
      'theme.warning': '#F9B84A',
      'theme.danger': '#F47C80',
      'theme.glass': true,
    },
  },
  {
    id: 'lagoon',
    values: {
      'theme.gradient': 'linear',
      'theme.gradient_angle': 135,
      'theme.background': '#04222B',
      'theme.background_end': '#0A3F4A',
      'theme.surface': '#0F4450',
      'theme.primary': '#0E7283',
      'theme.primary_end': '#0A5361',
      'theme.accent': '#FFC857',
      'theme.text': '#F0FAFB',
      'theme.text_on_primary': '#FFFFFF',
      'theme.text_on_accent': '#1F1600',
      'theme.text_on_danger': '#1A0505',
      'theme.success': '#7CD3A0',
      'theme.warning': '#FFC857',
      'theme.danger': '#FF8A80',
      'theme.glass': true,
    },
  },
  {
    id: 'plum',
    values: {
      'theme.gradient': 'radial',
      'theme.background': '#3A1D4D',
      'theme.background_end': '#1B0C27',
      'theme.surface': '#45265A',
      'theme.primary': '#7A3E9D',
      'theme.primary_end': '#56276F',
      'theme.accent': '#F5B8E0',
      'theme.text': '#FAF4FC',
      'theme.text_on_primary': '#FFFFFF',
      'theme.text_on_accent': '#2A0F22',
      'theme.text_on_danger': '#1A0505',
      'theme.success': '#8AD39A',
      'theme.warning': '#F7C05C',
      'theme.danger': '#FF8F8F',
      'theme.glass': true,
    },
  },
];

/** What choosing a palette needs of the settings form (`settings_form`). */
export interface palette_form {
  scope: scope_t;
  value(key: string): unknown;
  saved(key: string): { value: unknown };
  set(key: string, value: unknown): void;
  revert(key: string): void;
}

/**
 * Fill the form with a palette, replacing the edits of every setting a palette decides. At bank
 * level, values that are the same already stay untouched. A branch gets every value, so that its
 * palette stays whole when the bank's colours change later.
 */
export function apply_palette(form: palette_form, palette: palette_t): void {
  for (const key of PALETTE_KEYS) {
    const value = palette.values[key];
    if (value === undefined || (form.scope === 'global' && same(form.saved(key).value, value))) form.revert(key);
    else form.set(key, value);
  }
}

/** The palette the form shows now, if its values are exactly one of them. */
export function current_palette(value: (key: string) => unknown): string | null {
  return PALETTES.find((p) => Object.entries(p.values).every(([k, v]) => same(value(k), v)))?.id ?? null;
}
