import { readFileSync } from 'node:fs';
import { beforeEach, describe, expect, it, vi } from 'vitest';
import { contrast_warnings } from '../../src/lib/branding/contrast';
import { apply_palette, current_palette, PALETTES, PALETTE_KEYS } from '../../src/lib/branding/palettes';
import { contrast, contrast_pairs, is_color, theme_from } from '../../src/lib/preview/look';
import { forget_schema, settings_form, type settings_api } from '../../src/lib/settings/form.svelte';
import ar from '../../src/lib/i18n/ar.json';
import en from '../../src/lib/i18n/en.json';
import fr from '../../src/lib/i18n/fr.json';

const DEFS = (
  JSON.parse(readFileSync(new URL('../../../contracts/settings.json', import.meta.url), 'utf8')) as { settings: { key: string; default?: unknown }[] }
).settings;
const by_key = new Map(DEFS.map((d) => [d.key, d])) as never;
const palette = (id: string) => PALETTES.find((p) => p.id === id)!;

async function form_at(scope: 'global' | 'branch', stored: Record<string, unknown> = {}) {
  const read = vi.fn(async (level: string) => ({
    values: level === 'global' ? Object.entries(stored).map(([key, value]) => ({ key, scope: level, scope_id: null, value, updated_at: '', updated_by: null })) : [],
    effective: {},
  }));
  const patch = vi.fn(async () => ({ values: [], effective: {} }));
  const form = new settings_form({ schema: async () => DEFS, read, patch } as unknown as settings_api);
  await form.load({ scope, scope_id: scope === 'branch' ? 1 : null, branch_id: 1 });
  return { form, patch };
}

beforeEach(() => forget_schema());

describe('ready-made palettes', () => {
  it('cover every theme setting of the contract', () => {
    const theme_keys = DEFS.map((d) => d.key).filter((k) => k.startsWith('theme.'));
    expect([...PALETTE_KEYS].sort()).toEqual(theme_keys.sort());
  });

  it.each(PALETTES.map((p) => [p.id, p] as const))('%s is complete, named and readable', (id, p) => {
    // A radial gradient has no direction; no gradient, no second colour either.
    const gradient = p.values['theme.gradient'];
    const unused = gradient === 'none' ? ['theme.gradient_angle', 'theme.background_end', 'theme.primary_end'] : gradient === 'radial' ? ['theme.gradient_angle'] : [];
    expect(Object.keys(p.values).sort()).toEqual(PALETTE_KEYS.filter((k) => !unused.includes(k)).sort());
    for (const dictionary of [fr, en, ar] as Record<string, unknown>[]) expect(dictionary[`branding.palette.${id}`]).toBeTruthy();

    const theme = theme_from((k) => p.values[k]);
    const weak = contrast_pairs(theme).filter((c) => contrast(c.fg, c.bg) < (c.large ? 3 : 4.5));
    expect(weak).toEqual([]);
    expect(Object.values(p.values).filter((v) => typeof v === 'string' && v.startsWith('#')).every(is_color)).toBe(true);
    expect(contrast_warnings((k) => p.values[k], by_key)).toEqual([]);
  });

  it('fill in the form without saving, and are recognised', async () => {
    const { form, patch } = await form_at('global');
    expect(current_palette((k) => form.value(k))).toBe('neutral');
    apply_palette(form, palette('lagoon'));
    expect(current_palette((k) => form.value(k))).toBe('lagoon');
    expect(patch).not.toHaveBeenCalled();
    form.set('theme.accent', '#FFFFFF');
    expect(current_palette((k) => form.value(k))).toBeNull();
  });

  it('replace one another, leaving no edit behind', async () => {
    const { form } = await form_at('global');
    form.set('brand.logo', 4);
    apply_palette(form, palette('lagoon'));
    apply_palette(form, palette('neutral'));
    expect(form.edits).toEqual({ 'brand.logo': 4 });
  });

  it('give a branch every value, so that the bank can change its own later', async () => {
    const { form } = await form_at('branch', { 'theme.text': '#1E2A38' });
    apply_palette(form, palette('light'));
    expect(form.edits).toEqual(palette('light').values);
  });

  it('save only what the form shows', async () => {
    const { form, patch } = await form_at('global', palette('lagoon').values);
    apply_palette(form, palette('light'));
    expect(await form.save()).toBe('saved');
    const sent = (patch.mock.calls[0] as unknown[])[2] as Record<string, unknown>;
    expect(sent).toMatchObject({ 'theme.gradient': 'none', 'theme.background': '#FFFFFF' });
    expect(Object.keys(sent)).not.toContain('theme.background_end');
  });
});
