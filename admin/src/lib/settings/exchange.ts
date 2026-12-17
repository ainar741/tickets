// Exchange rates (005): the value of `exchange.rates` (models.schema.json exchange_rates), the
// flags built into the TV app, and prices written as the TV writes them.
import { base } from '$app/paths';
import { asset_url } from '$lib/preview/model';
import type { asset } from '$lib/api/types';

/** A price is `''` while its field is empty. */
export interface exchange_rate {
  currency: string;
  unit: number;
  buy: number | '';
  sell: number | '';
  image: number | null;
}

export const MAX_RATES = 20;
export const UNITS = [1, 100] as const;
export const CURRENCY = /^[A-Z]{3}$/;

/** Currencies with a flag in the apps: the files of `static/flags` and `tv-display/flags`. */
export const FLAGS = [
  'AED', 'AUD', 'BHD', 'CAD', 'CHF', 'CNY', 'DKK', 'EGP', 'EUR', 'GBP', 'JOD', 'JPY', 'KWD', 'LYD', 'MAD', 'MRU', 'NOK', 'OMR', 'QAR', 'RUB',
  'SAR', 'SEK', 'TND', 'TRY', 'USD',
] as const;

export const rates_of = (value: unknown): exchange_rate[] => (Array.isArray(value) ? (value as exchange_rate[]) : []);

/** What the TV shows beside the code: the bank's image, else the built-in flag, else nothing. */
export function rate_image(rate: Pick<exchange_rate, 'currency' | 'image'>, assets: readonly asset[]): string | null {
  return asset_url(assets, rate.image) ?? ((FLAGS as readonly string[]).includes(rate.currency) ? `${base}/flags/${rate.currency}.png` : null);
}

/** 2 to 4 decimals, as on the TV: 145.2 → 145.20, 0.9513 → 0.9513. */
export const price = (v: number | ''): string => (typeof v === 'number' ? v.toFixed(4).replace(/0{1,2}$/, '') : '—');

export const rate_name = (r: Pick<exchange_rate, 'currency' | 'unit'>): string => (r.unit > 1 ? `${r.unit} ${r.currency}` : r.currency);
