// 005 US2 independent test: turn the rates on, add EUR and a currency with an uploaded image,
// put them in order and save. A bad row is pointed out and saves nothing; a used image cannot
// be deleted; the TV preview shows the rates.
import type { Page } from '@playwright/test';
import { api_of, expect, login_as, test } from './fixtures';

const RATES = 'exchange.rates';
const field = (page: Page, i: number, part: string) => page.locator(`[name="${RATES}.${i}.${part}"]`);
const rows = (page: Page) => page.getByTestId('rate');

/** A 2×2 PNG. */
const PNG = Buffer.from('iVBORw0KGgoAAAANSUhEUgAAAAIAAAACCAIAAAD91JpzAAAAEElEQVR4nGP4z8DAwMAAAAwAAf9cB9kAAAAASUVORK5CYII=', 'base64');

async function upload_icon(page: Page): Promise<number> {
  const r = await api_of(page).post('/assets', { multipart: { kind: 'icon', name: 'cfa', file: { name: 'cfa.png', mimeType: 'image/png', buffer: PNG } } });
  expect(r.status()).toBe(201);
  return ((await r.json()) as { id: number }).id;
}

async function stored_rates(page: Page): Promise<unknown> {
  const { values } = (await (await api_of(page).get('/settings?scope=global')).json()) as { values: { key: string; value: unknown }[] };
  return values.find((v) => v.key === RATES)?.value;
}

async function add(page: Page, currency: string, buy: string, sell: string): Promise<number> {
  const i = await rows(page).count();
  await page.getByTestId('rate-add').click();
  await field(page, i, 'currency').fill(currency);
  await field(page, i, 'buy').fill(buy);
  await field(page, i, 'sell').fill(sell);
  return i;
}

test.describe('US14 exchange rates', () => {
  test('rates added, ordered, saved, and their image protected', async ({ page }) => {
    await login_as(page, 'admin', 'settings?branch=1');
    const image = await upload_icon(page);
    await page.goto('displays/ticker?branch=1');
    await expect(page.locator('nav.tabs [aria-current=page]')).toHaveText('Bandeau défilant');
    // The list shows once the rates are on.
    await expect(page.getByTestId('rate-add')).toHaveCount(0);
    await page.locator('[name="exchange.show_rates"]').check();

    const xof = await add(page, 'xof', '22', '23.5');
    await expect(field(page, xof, 'currency')).toHaveValue('XOF');
    await expect(rows(page).nth(xof).getByTestId('rate-image')).toHaveCount(0); // no flag for it
    await field(page, xof, 'unit').selectOption('100');
    await field(page, xof, 'image').selectOption(String(image));
    await expect(rows(page).nth(xof).getByTestId('rate-image')).toHaveAttribute('src', `/assets/${image}/file`);
    const eur = await add(page, 'eur', '145.2', '147.8');
    await expect(rows(page).nth(eur).getByTestId('rate-image')).toHaveAttribute('src', /\/flags\/EUR\.png$/);

    await page.getByTestId('rate-up').nth(eur).click(); // EUR first
    await expect(page.getByTestId('tv-ticker')).toContainText('EUR'); // the preview, before saving
    await expect(field(page, 0, 'currency')).toHaveValue('EUR');
    await page.getByTestId('settings-save').click();
    await expect(page.getByTestId('setting-edited')).toHaveCount(0);
    expect(await stored_rates(page)).toEqual([
      { currency: 'EUR', unit: 1, buy: 145.2, sell: 147.8, image: null },
      { currency: 'XOF', unit: 100, buy: 22, sell: 23.5, image },
    ]);
    if (process.env.BQ_TEST_SHOTS) await page.screenshot({ path: `${process.env.BQ_TEST_SHOTS}/admin-rates.png` });

    const refused = await api_of(page).delete(`/assets/${image}`);
    expect(refused.status()).toBe(409);

    // The TV gets them.
    const live = (await (await api_of(page).get('/live?client=display&branch_id=1&display_key=e2e-rates')).json()) as { settings: Record<string, unknown> };
    expect(live.settings[RATES]).toHaveLength(2);
  });

  test('a wrong row is pointed out and nothing is saved', async ({ page }) => {
    await login_as(page, 'admin', 'displays/ticker?branch=1');
    await page.locator('[name="exchange.show_rates"]').check();
    await add(page, 'EUR', '145', '147');
    await add(page, 'EUR', '', '0');
    await page.getByTestId('settings-save').click();
    await expect(field(page, 1, 'currency')).toHaveAttribute('aria-invalid', 'true');
    await expect(field(page, 1, 'buy')).toHaveAttribute('aria-invalid', 'true');
    await expect(field(page, 1, 'sell')).toHaveAttribute('aria-invalid', 'true');
    await expect(rows(page).nth(1).getByRole('alert')).toHaveCount(3);
    expect(await stored_rates(page)).toBeUndefined();
  });

  test('managers read the rates; the TV preview shows them', async ({ page }) => {
    await login_as(page, 'super', 'settings?branch=1');
    const r = await api_of(page).patch('/settings', { data: { scope: 'global', values: { 'exchange.show_rates': true, [RATES]: [{ currency: 'USD', unit: 1, buy: 130, sell: 132.5, image: null }] } } });
    expect(r.ok()).toBeTruthy();
    await page.goto('branding?branch=1');
    await expect(page.getByTestId('tv-ticker')).toContainText('USD');
    await expect(page.getByTestId('tv-ticker')).toContainText('130.00');

    await login_as(page, 'manager', 'displays/ticker?branch=1');
    const value = page.locator(`[data-testid="setting-value"][data-name="${RATES}"]`);
    await expect(value).toContainText('USD');
    await expect(value).toContainText('132.50');
    await expect(page.getByTestId('rate-add')).toHaveCount(0);
  });
});
