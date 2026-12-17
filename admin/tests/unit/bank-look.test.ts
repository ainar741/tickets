// 004 US5: the bank's theme as the admin's CSS variables (research R11). The admin has small
// text everywhere, so every text pair needs 4.5:1, with any palette a bank may choose.
import { readFileSync } from 'node:fs';
import { describe, expect, it } from 'vitest';
import type { asset } from '../../src/lib/api/types';
import { look_of } from '../../src/lib/look/bank_look.svelte';
import { admin_tokens, card_surfaces, chart_series, color_distance, font_stacks, pick_logo, text_surfaces } from '../../src/lib/look/tokens';
import { contrast, css_background, glass_border, glass_fill, NEUTRAL, over, theme_from } from '../../src/lib/preview/look';

const PALETTES: Record<string, Record<string, unknown>> = {
  neutral: {},
  // A light bank palette, where the primary and the accent are almost the same green.
  light: {
    'theme.background': '#FFFFFF', 'theme.surface': '#EDF2EA', 'theme.primary': '#4C8C1E', 'theme.accent': '#3E7A17',
    'theme.text': '#404041', 'theme.text_on_accent': '#FFFFFF', 'theme.success': '#4C8C1E', 'theme.warning': '#B26A00', 'theme.danger': '#C62828',
  },
  dark_gradient: {
    'theme.gradient': 'linear', 'theme.background': '#06210F', 'theme.background_end': '#0D3B1C', 'theme.surface': '#123D22',
    'theme.primary': '#3E7A17', 'theme.primary_end': '#2A5E10', 'theme.accent': '#8BD45E', 'theme.text': '#F2F7EF',
    'theme.text_on_accent': '#0B1F0F', 'theme.danger': '#F47C80', 'theme.text_on_danger': '#1A0505',
  },
  solid_red: {
    'theme.glass': false, 'theme.background': '#F4F4F4', 'theme.surface': '#FFFFFF', 'theme.primary': '#D71920', 'theme.accent': '#FFC72C',
    'theme.text': '#1A1A1A',
  },
};
const theme = (over_values: Record<string, unknown> = {}) => theme_from((k) => over_values[k] ?? NEUTRAL[k]);

describe('bank look of the admin', () => {
  it('maps the theme to the CSS variables', () => {
    const t = theme(PALETTES.dark_gradient);
    const v = admin_tokens(t);
    expect(v['--bg']).toBe(css_background(t));
    expect(v['--surface']).toBe(glass_fill(t));
    expect(v['--border']).toBe(glass_border(t));
    expect(v['--text']).toBe('#F2F7EF');
    expect(v['--primary']).toBe('#3E7A17');
    expect(v['--on-primary']).toBe('#FFFFFF');
    expect(v['--primary-fill']).toMatch(/^linear-gradient\(135deg, /);
    expect(v['color-scheme']).toBe('dark');
    expect(admin_tokens(theme(PALETTES.light))['color-scheme']).toBe('light');
  });

  it('keeps inputs, dialogs and menus solid, even with glass on', () => {
    for (const p of Object.values(PALETTES)) {
      const v = admin_tokens(theme(p));
      expect(v['--field']).toMatch(/^#[0-9A-F]{6}$/);
      expect(v['--surface-solid']).toBe(theme(p).surface);
    }
  });

  it('falls back to the text colour when muted text would be too faint', () => {
    // Grey text that just passes on white: nothing fainter is readable.
    const v = admin_tokens(theme({ ...PALETTES.light, 'theme.surface': '#FFFFFF', 'theme.text': '#6B6B6B' }));
    expect(v['--text-muted']).toBe('#6B6B6B');
    expect(admin_tokens(theme())['--text-muted']).not.toBe('#FFFFFF');
  });

  it.each(Object.entries(PALETTES))('keeps every text readable (%s)', (_name, p) => {
    const t = theme(p);
    const v = admin_tokens(t);
    for (const bg of text_surfaces(t)) {
      for (const k of ['--text', '--text-muted', '--link', '--success', '--warning', '--danger']) {
        expect(contrast(v[k]!, bg), `${k} ${v[k]} on ${bg}`).toBeGreaterThanOrEqual(4.5);
      }
    }
    for (const k of ['success', 'warning', 'danger']) expect(contrast(v[`--${k}`]!, v[`--${k}-bg`]!), k).toBeGreaterThanOrEqual(4.5);
    for (const fill of v['--primary-fill']!.match(/#[0-9A-F]{6}/g)!) expect(contrast(v['--on-primary']!, fill)).toBeGreaterThanOrEqual(4.5);
    expect(contrast(v['--on-danger']!, v['--danger-fill']!)).toBeGreaterThanOrEqual(4.5);
    for (const bg of card_surfaces(t)) expect(contrast(v['--mark']!, bg)).toBeGreaterThanOrEqual(3);
  });

  it.each(Object.entries(PALETTES))('gives the charts four colours that can be told apart (%s)', (_name, p) => {
    const t = theme(p);
    const series = chart_series(t);
    expect(series).toHaveLength(4);
    // The two lines of a chart stand out from the card and from each other.
    for (const c of series.slice(0, 2)) for (const bg of card_surfaces(t)) expect(contrast(c, bg)).toBeGreaterThanOrEqual(3);
    expect(color_distance(series[0]!, series[1]!)).toBeGreaterThanOrEqual(0.15);
    for (let i = 0; i < 4; i++) for (let j = 0; j < i; j++) expect(color_distance(series[i]!, series[j]!), `${series[i]} ${series[j]}`).toBeGreaterThanOrEqual(0.08);
  });

  it('takes the logo made for the background', () => {
    const url = (id: unknown) => (typeof id === 'number' ? `/assets/${id}/file` : null);
    const brand = { 'brand.logo': 1, 'brand.logo_mono': 2 } as Record<string, unknown>;
    expect(pick_logo((k) => brand[k], url, true)).toBe('/assets/1/file');
    expect(pick_logo((k) => brand[k], url, false)).toBe('/assets/2/file');
    expect(pick_logo((k) => ({ 'brand.logo': 1 }) [k as 'brand.logo'], url, false)).toBe('/assets/1/file');
    expect(pick_logo(() => null, url, true)).toBeNull();
  });

  it("puts the bank's fonts before the bundled ones, the Arabic one first in Arabic", () => {
    expect(font_stacks('bank-l', 'bank-a')).toEqual({
      '--font-latin': '"bank-l", "IBM Plex Sans", "bank-a", "IBM Plex Sans Arabic"',
      '--font-arabic': '"bank-a", "IBM Plex Sans Arabic", "bank-l", "IBM Plex Sans"',
    });
    expect(font_stacks(null, null)['--font-latin']).toBe('"IBM Plex Sans", "IBM Plex Sans Arabic"');
  });

  it('mixes as the eye sees it', () => {
    expect(over('#FFFFFF', 1, '#000000')).toBe('#FFFFFF');
    expect(color_distance('#FFFFFF', '#FFFFFF')).toBe(0);
  });
});

describe('src/app.css', () => {
  it('starts with the neutral theme of the contract', () => {
    const css = readFileSync(new URL('../../src/app.css', import.meta.url), 'utf8');
    const block = css.split('/* bank look: defaults */')[1]!.split('/* end of the bank look */')[0]!;
    const vars = Object.fromEntries([...block.matchAll(/^\s*([\w-]+): (.+);$/gm)].map((m) => [m[1], m[2]]));
    expect(vars).toEqual(admin_tokens(theme()));
  });
});

describe('look_of', () => {
  it('keeps the look only, with the files it points at', () => {
    const file = (id: number, kind: string) => ({ id, kind, url: `/assets/${id}/file` }) as asset;
    const look = look_of(
      { 'theme.primary': '#123456', 'brand.name': { fr: 'B', en: 'B', ar: 'B' }, 'brand.logo': 1, 'brand.font_latin': 3, 'brand.font_arabic': 1, 'ui.default_language': 'fr' },
      [file(1, 'logo'), file(3, 'font')],
    );
    expect(Object.keys(look.settings)).toEqual(['theme.primary', 'brand.name']);
    expect(look.logo_url).toBe('/assets/1/file');
    expect(look.font_latin).toEqual({ id: 3, kind: 'font', url: '/assets/3/file' });
    expect(look.font_arabic).toBeNull(); // a logo is not a font
  });
});
