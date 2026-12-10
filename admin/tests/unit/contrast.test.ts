import { describe, expect, it } from 'vitest';
import { CONTRAST_PAIRS, contrast_ratio, contrast_warnings, format_ratio, LARGE_RATIO, luminance, MIN_RATIO } from '../../src/lib/branding/contrast';

const ALL = ['dashboard', 'display', 'kiosk', 'counter'];
const defs = new Map(
  [
    'theme.text', 'theme.background', 'theme.background_end', 'theme.surface', 'theme.text_on_primary', 'theme.primary',
    'theme.primary_end', 'theme.text_on_accent', 'theme.accent', 'theme.text_on_danger', 'theme.danger',
  ].map((k) => [k, { audience: ALL }]),
) as never;

/** The contract defaults: every pair is readable. */
const DEFAULTS: Record<string, string> = {
  'theme.primary': '#0B3D91',
  'theme.accent': '#F2A900',
  'theme.background': '#061E48',
  'theme.surface': '#0E2F66',
  'theme.text': '#FFFFFF',
  'theme.text_on_primary': '#FFFFFF',
  'theme.text_on_accent': '#1A1A1A',
  'theme.text_on_danger': '#FFFFFF',
  'theme.danger': '#E53935',
  'theme.gradient': 'none',
  'theme.background_end': '#061E48',
  'theme.primary_end': '#0B3D91',
};

describe('luminance and contrast_ratio (WCAG 2.1)', () => {
  it('gives 0 for black and 1 for white', () => {
    expect(luminance('#000000')).toBe(0);
    expect(luminance('#FFFFFF')).toBeCloseTo(1, 10);
  });

  it('gives 21:1 for black on white, 1:1 for a colour on itself, in either order', () => {
    expect(contrast_ratio('#000000', '#FFFFFF')).toBeCloseTo(21, 10);
    expect(contrast_ratio('#FFFFFF', '#000000')).toBeCloseTo(21, 10);
    expect(contrast_ratio('#0B3D91', '#0b3d91')).toBe(1);
  });

  it('matches known values', () => {
    // #777777 on white is the classic 4.48:1, just under AA.
    expect(contrast_ratio('#777777', '#FFFFFF')).toBeCloseTo(4.48, 2);
    expect(contrast_ratio('#767676', '#FFFFFF')).toBeCloseTo(4.54, 2);
  });

  it('ignores what is not a #RRGGBB colour', () => {
    expect(luminance('#FFF')).toBeNull();
    expect(luminance('red')).toBeNull();
    expect(luminance(null)).toBeNull();
    expect(contrast_ratio('#FFFFFF', '')).toBeNull();
  });

  it('rounds the shown ratio down', () => {
    expect(format_ratio(4.4799)).toBe('4.4');
    expect(format_ratio(21)).toBe('21.0');
  });
});

describe('contrast_warnings', () => {
  const at = (over: Record<string, string>) => (k: string) => ({ ...DEFAULTS, ...over })[k];

  it('has nothing to say about the defaults', () => {
    expect(contrast_warnings(at({}), defs)).toEqual([]);
  });

  it('checks the pairs of look-rendering §4, large text at 3:1', () => {
    expect(CONTRAST_PAIRS.map((p) => `${p.fg}/${p.bg} ${p.min}${p.gradient ? ' gradient' : ''}`)).toEqual([
      'theme.text/theme.background 4.5',
      'theme.text/theme.background_end 4.5 gradient',
      'theme.text/theme.surface 4.5',
      'theme.text_on_primary/theme.primary 3',
      'theme.text_on_primary/theme.primary_end 3 gradient',
      'theme.text_on_accent/theme.accent 4.5',
      'theme.text_on_danger/theme.danger 3',
    ]);
  });

  it('checks the second colours only while a gradient is on', () => {
    const dark_end = { 'theme.background_end': '#F2F2F2', 'theme.primary_end': '#FFFFFF' };
    expect(contrast_warnings(at(dark_end), defs)).toEqual([]);
    for (const gradient of ['linear', 'radial']) {
      const w = contrast_warnings(at({ ...dark_end, 'theme.gradient': gradient }), defs);
      expect(w.map((x) => `${x.fg}/${x.bg}`)).toEqual(['theme.text/theme.background_end', 'theme.text_on_primary/theme.primary_end']);
    }
  });

  it('lets text on primary and danger surfaces pass at 3:1, being always large', () => {
    // White on a bank green: 4.14:1, fine for large text.
    expect(contrast_warnings(at({ 'theme.primary': '#4C8C1E' }), defs)).toEqual([]);
    const w = contrast_warnings(at({ 'theme.danger': '#F47C80' }), defs);
    expect(w).toMatchObject([{ fg: 'theme.text_on_danger', bg: 'theme.danger', min: LARGE_RATIO }]);
    expect(w[0]!.ratio).toBeLessThan(LARGE_RATIO);
  });

  it('names the pair, the ratio and the screens, not the dashboard', () => {
    const w = contrast_warnings(at({ 'theme.text_on_primary': '#1A4CA0' }), defs);
    expect(w).toHaveLength(1);
    expect(w[0]).toMatchObject({ fg: 'theme.text_on_primary', bg: 'theme.primary', min: LARGE_RATIO, screens: ['display', 'kiosk', 'counter'] });
    expect(w[0]!.ratio).toBeLessThan(LARGE_RATIO);
  });

  it('flags one text colour against both backgrounds it is drawn on', () => {
    const w = contrast_warnings(at({ 'theme.text': '#0E2F66' }), defs);
    expect(w.map((x) => x.bg)).toEqual(['theme.background', 'theme.surface']);
    expect(w.every((x) => x.min === MIN_RATIO)).toBe(true);
  });

  it('keeps only the screens both colours are used on', () => {
    const narrow = new Map([...(defs as Map<string, unknown>)]) as Map<string, { audience: string[] }>;
    narrow.set('theme.accent', { audience: ['dashboard', 'kiosk'] });
    const w = contrast_warnings(at({ 'theme.text_on_accent': '#F2A901' }), narrow as never);
    expect(w[0]!.screens).toEqual(['kiosk']);
  });

  it('skips a pair while a colour is being typed', () => {
    expect(contrast_warnings(at({ 'theme.text': '#06' }), defs)).toEqual([]);
  });
});
