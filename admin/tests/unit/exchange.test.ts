import { readdirSync } from 'node:fs';
import { describe, expect, it } from 'vitest';
import { asset_references, levels_to_read } from '../../src/lib/branding/asset_refs';
import { FLAGS, price, rate_image, rate_name } from '../../src/lib/settings/exchange';
import { validate_setting } from '../../src/lib/settings/validate';

const DEF = { key: 'exchange.rates', type: 'exchangeRates', scopes: ['global', 'branch'], asset_kinds: ['icon'] } as never;
const ASSETS = [
  { id: 7, kind: 'icon', language: null, url: '/assets/7/file' },
  { id: 8, kind: 'logo', language: null, url: '/assets/8/file' },
] as never[];
const rate = (change: object = {}) => ({ currency: 'EUR', unit: 1, buy: 145.2, sell: 147.8, image: null, ...change });
const codes = (value: unknown) =>
  Object.fromEntries(Object.entries(validate_setting(DEF, value, { assets: ASSETS })).map(([path, m]) => [path.replace('exchange.rates.', ''), m.key]));

describe('exchange rates', () => {
  it('has the same flags in the list, the dashboard and the TV app', () => {
    const files = (dir: string) => readdirSync(dir).filter((f) => f.endsWith('.png')).map((f) => f.slice(0, -4)).sort();
    expect(files('static/flags')).toEqual([...FLAGS]);
    expect(files('../tv-display/flags')).toEqual([...FLAGS]);
  });

  it('writes prices and names as the TV does', () => {
    expect([145.2, 90, 0.9513, 85.123].map(price)).toEqual(['145.20', '90.00', '0.9513', '85.123']);
    expect(price('')).toBe('—');
    expect(rate_name({ currency: 'JPY', unit: 100 })).toBe('100 JPY');
  });

  it("shows the bank's image, else the built-in flag, else nothing", () => {
    expect(rate_image({ currency: 'EUR', image: 7 }, ASSETS)).toBe('/assets/7/file');
    expect(rate_image({ currency: 'EUR', image: null }, ASSETS)).toMatch(/\/flags\/EUR\.png$/);
    expect(rate_image({ currency: 'XOF', image: null }, ASSETS)).toBeNull();
  });

  it('checks every row', () => {
    expect(codes([])).toEqual({});
    expect(codes([rate(), rate({ currency: 'JPY', unit: 100, image: 7 })])).toEqual({});
    expect(codes([rate(), rate(), rate({ currency: '', buy: '', sell: 0, unit: 5, image: 8 }), rate({ currency: 'US', image: 99 })])).toEqual({
      '1.currency': 'issue.duplicate_item',
      '2.currency': 'issue.required',
      '2.unit': 'issue.not_in_options',
      '2.buy': 'issue.required',
      '2.sell': 'issue.out_of_range_min',
      '2.image': 'issue.asset_kind',
      '3.currency': 'issue.invalid_format',
      '3.image': 'issue.asset_not_found',
    });
    expect(Object.keys(codes(Array.from({ length: 21 }, (_, i) => rate({ currency: `A${String.fromCharCode(65 + i)}A` }))))).toEqual(['exchange.rates']);
  });

  it('counts the images as used assets, once per level', () => {
    const refs = asset_references([DEF], [{ scope: 'global', scope_id: null, values: [{ key: 'exchange.rates', value: [rate({ image: 7 }), rate({ image: 7 }), rate()] }] }], []);
    expect([...refs]).toEqual([[7, [{ kind: 'setting', key: 'exchange.rates', scope: 'global', scope_id: null }]]]);
    expect(levels_to_read([DEF], [{ id: 3 }], [])).toHaveLength(2);
  });
});
