import { readFileSync } from 'node:fs';
import { describe, expect, it } from 'vitest';
import {
  NEUTRAL,
  contrast,
  contrast_pairs,
  css_background,
  css_primary,
  css_style,
  glass_border,
  glass_fill,
  glass_highlight,
  is_light,
  mix,
  number_color,
  over,
  pick_text,
  theme_from,
  with_alpha,
} from '../../src/lib/preview/look';

// The three reference palettes of specs/004-look-refresh/quickstart.md, the same values as
// qt-look/tests/tst_look.cpp.
const DEFAULT: Record<string, unknown> = { ...NEUTRAL };
const BNA_LIGHT: Record<string, unknown> = {
  ...NEUTRAL,
  'theme.background': '#FFFFFF',
  'theme.background_end': '#FFFFFF',
  'theme.surface': '#EDF2EA',
  'theme.primary': '#4C8C1E',
  'theme.primary_end': '#4C8C1E',
  'theme.accent': '#3E7A17',
  'theme.text': '#404041',
  'theme.text_on_primary': '#FFFFFF',
  'theme.text_on_accent': '#FFFFFF',
  'theme.danger': '#C62828',
};
const BNA_DARK: Record<string, unknown> = {
  ...NEUTRAL,
  'theme.gradient': 'linear',
  'theme.background': '#06210F',
  'theme.background_end': '#0D3B1C',
  'theme.surface': '#123D22',
  'theme.primary': '#3E7A17',
  'theme.primary_end': '#2A5E10',
  'theme.accent': '#8BD45E',
  'theme.text': '#F2F7EF',
  'theme.text_on_primary': '#FFFFFF',
  'theme.text_on_accent': '#0B1F0F',
  'theme.danger': '#F47C80',
  'theme.text_on_danger': '#1A0505',
};
const PALETTES = { default: DEFAULT, bna_light: BNA_LIGHT, bna_dark: BNA_DARK };
const theme = (values: Record<string, unknown>) => theme_from((k) => values[k]);

describe('look rules', () => {
  it('measures contrast as WCAG does', () => {
    expect(Math.round(contrast('#FFFFFF', '#000000') * 100)).toBe(2100);
    expect(Math.round(contrast('#777777', '#FFFFFF') * 100)).toBe(448);
    expect(contrast('#0B3D91', '#FFFFFF')).toBe(contrast('#FFFFFF', '#0B3D91'));
  });

  it('mixes and composites colours', () => {
    expect(mix('#000000', '#FFFFFF', 0.5)).toBe('#808080');
    expect(with_alpha('#112233', 0.5)).toBe('rgba(17, 34, 51, 0.5019607843137255)');
    expect(with_alpha('#112233', 1)).toBe('#112233');
    expect(over('#FFFFFF', 0.5, '#000000')).toBe('#808080');
    expect(is_light('#FFFFFF')).toBe(true);
    expect(is_light('#061E48')).toBe(false);
  });

  it('picks the preferred text only when it is readable', () => {
    expect(pick_text('#FFFFFF', '#3E7A17', '#404041', 3)).toBe('#3E7A17');
    expect(pick_text('#FFFFFF', '#F2E600', '#404041', 3)).toBe('#404041');
  });

  it('keeps a service code readable on any service colour', () => {
    for (const bg of ['#FFFF00', '#FFFFFF', '#000000', '#767676', '#777777', '#4C8C1E', '#F2A900', '#24508F'])
      expect(contrast(pick_text(bg, '#FFFFFF', '#000000'), bg), bg).toBeGreaterThanOrEqual(4.5);
  });

  it('draws glass from the surface and the text colour', () => {
    const dark = theme(DEFAULT);
    const light = theme(BNA_LIGHT);
    // Qt's #9E0E2F66 and #29FFFFFF: the same alpha (158 and 41 of 255).
    expect(glass_fill(dark)).toBe(`rgba(14, 47, 102, ${158 / 255})`);
    expect(glass_border(dark)).toBe(`rgba(255, 255, 255, ${41 / 255})`);
    expect(glass_border(light)).toBe(`rgba(64, 64, 65, ${41 / 255})`);
    expect(glass_highlight(light)).toBe('transparent');
    expect(glass_highlight(dark)).not.toBe('transparent');
    expect(glass_fill(theme({ ...DEFAULT, 'theme.glass': false }))).toBe('#0E2F66');
  });

  it('writes the gradient as CSS', () => {
    expect(css_background(theme(DEFAULT))).toBe('#061E48');
    expect(css_background(theme(BNA_DARK))).toBe('linear-gradient(135deg, #06210F, #0D3B1C)');
    expect(css_primary(theme({ ...BNA_DARK, 'theme.gradient': 'radial' }))).toBe(
      'radial-gradient(circle farthest-corner, #3E7A17, #2A5E10)',
    );
  });

  it('gives the previews one style string with the gradient and the readable number', () => {
    const style = css_style(theme(BNA_DARK), ['--p-cols:2', '']);
    expect(style).toContain('--p-bg-fill:linear-gradient(135deg, #06210F, #0D3B1C)');
    expect(style).toContain('--p-primary-fill:linear-gradient(135deg, #3E7A17, #2A5E10)');
    expect(style).toContain('--p-on-danger:#1A0505');
    expect(style.endsWith(';--p-cols:2')).toBe(true);
    // The light green accent is readable on the dark page but not on the green primary.
    expect(style).toContain('--p-number-on-bg:#8BD45E');
    expect(style).toContain('--p-number-on-primary:#FFFFFF');
    expect(css_style(theme(DEFAULT))).toContain('--p-bg-fill:#061E48');
  });

  it('uses the accent for a number only when it is readable on every colour of the surface', () => {
    expect(number_color('#F2A900', ['#0B3D91'], '#FFFFFF')).toBe('#F2A900');
    expect(number_color('#F2A900', ['#0B3D91', '#F2E600'], '#FFFFFF')).toBe('#FFFFFF');
  });

  it('falls back on missing or invalid values', () => {
    const t = theme({ 'theme.primary': 'blue', 'theme.gradient': 'conic', 'theme.gradient_angle': 999, 'theme.glass': 'yes' });
    expect(t).toMatchObject({ primary: '#0B3D91', gradient: 'none', gradient_angle: 135, glass: true, is_light: false });
    // A bank that never set the second colours: they repeat the first.
    const old = theme_from((k) => ({ 'theme.primary': '#4C8C1E', 'theme.background': '#FFFFFF' })[k], {});
    expect(old).toMatchObject({ primary_end: '#4C8C1E', background_end: '#FFFFFF', surface: '#FFFFFF', is_light: true });
  });

  it.each(Object.entries(PALETTES))('keeps every pair readable with the %s palette', (_name, values) => {
    const pairs = contrast_pairs(theme(values));
    expect(pairs.length).toBeGreaterThanOrEqual(7);
    const failures = pairs
      .filter((p) => contrast(p.fg, p.bg) < (p.large ? 3 : 4.5))
      .map((p) => `${p.name}: ${p.fg} on ${p.bg} = ${contrast(p.fg, p.bg).toFixed(2)}`);
    expect(failures).toEqual([]);
  });

  it('uses the contract defaults as its neutral theme', () => {
    const catalog = JSON.parse(readFileSync(new URL('../../../contracts/settings.json', import.meta.url), 'utf8')) as {
      settings: { key: string; default?: unknown }[];
    };
    const defaults = new Map(catalog.settings.map((d) => [d.key, d.default]));
    for (const [key, value] of Object.entries(NEUTRAL)) {
      if (defaults.has(key)) expect([key, defaults.get(key)]).toEqual([key, value]);
    }
  });
});
