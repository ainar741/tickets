// 004 US5: the admin wears the bank's look. A change made elsewhere shows in an open page within
// 5 seconds, without reloading; the sign-in page keeps the last look seen on this browser.
import type { Page } from '@playwright/test';
import { bearer, expect, login_as, MOCK, test } from './fixtures';

const LOOK = {
  'theme.background': '#06210F', 'theme.background_end': '#0D3B1C', 'theme.surface': '#123D22', 'theme.gradient': 'linear',
  'theme.primary': '#3E7A17', 'theme.primary_end': '#2A5E10', 'theme.accent': '#8BD45E', 'theme.text': '#F2F7EF',
};

async function patch_look(values: Record<string, unknown>) {
  const res = await fetch(`${MOCK}/settings`, {
    method: 'PATCH',
    headers: { ...(await bearer('super')), 'content-type': 'application/json' },
    body: JSON.stringify({ scope: 'global', scope_id: null, values }),
  });
  expect(res.ok, await res.text()).toBeTruthy();
}

async function upload_logo(): Promise<number> {
  const svg = '<svg xmlns="http://www.w3.org/2000/svg" width="80" height="40"><rect width="80" height="40" fill="#3e7a17"/></svg>';
  const form = new FormData();
  form.set('kind', 'logo');
  form.set('file', new Blob([svg], { type: 'image/svg+xml' }), 'bank.svg');
  const res = await fetch(`${MOCK}/assets`, { method: 'POST', headers: await bearer('super'), body: form });
  expect(res.ok, await res.clone().text()).toBeTruthy();
  return (await res.json()).id;
}

const css_var = (page: Page, name: string) => page.evaluate((n) => getComputedStyle(document.documentElement).getPropertyValue(n).trim().toUpperCase(), name);

test('an open page follows the look and the logo within 5 seconds; sign-in keeps it', async ({ page }) => {
  await login_as(page, 'manager', 'live?branch=1');
  await expect(page.getByTestId('live-badge')).toHaveAttribute('data-status', 'live');
  const default_primary = await css_var(page, '--primary');
  expect(default_primary).not.toBe('#3E7A17');

  const logo = await upload_logo();
  await patch_look({ ...LOOK, 'brand.logo': logo, 'brand.name': { fr: 'Banque Essai', en: 'Test Bank', ar: 'بنك' } });
  await expect.poll(() => css_var(page, '--primary'), { timeout: 5000 }).toBe('#3E7A17');
  await expect(page.locator('html')).toHaveCSS('background-image', /linear-gradient\(135deg, rgb\(6, 33, 15\), rgb\(13, 59, 28\)\)/);
  const in_header = page.getByTestId('brand').getByTestId('bank-logo');
  await expect(in_header).toBeVisible();
  expect(await in_header.evaluate((i: HTMLImageElement) => i.naturalWidth)).toBeGreaterThan(0);
  await expect(page.getByTestId('brand')).toContainText('Banque Essai');

  await page.locator('.signout').click();
  await expect(page.locator('input[name=username]')).toBeVisible();
  await page.reload({ waitUntil: 'commit' });
  // The background is the bank's before the app starts, then everything is.
  await expect.poll(() => page.evaluate(() => document.documentElement?.style.getPropertyValue('--bg'))).toContain('linear-gradient');
  await expect(page.locator('input[name=username]')).toBeVisible();
  expect(await css_var(page, '--primary')).toBe('#3E7A17');
  await expect(page.locator('form').getByTestId('bank-logo')).toBeVisible();
});

test('an agent, who may not read the settings, gets the look too', async ({ page }) => {
  await patch_look(LOOK);
  await login_as(page, 'agent1', 'agent');
  await expect.poll(() => css_var(page, '--primary'), { timeout: 5000 }).toBe('#3E7A17');
  await patch_look({ 'theme.primary': '#225588' });
  await expect.poll(() => css_var(page, '--primary'), { timeout: 5000 }).toBe('#225588');
});

test('without fonts of the bank, the bundled fonts are served by the admin itself', async ({ page }) => {
  const fonts: string[] = [];
  page.on('request', (r) => {
    if (r.resourceType() === 'font') fonts.push(r.url());
  });
  await login_as(page, 'manager', 'stats?branch=1');
  await expect(page.getByTestId('stats-summary')).toBeVisible();
  await page.evaluate(() => document.fonts.ready);
  expect(await page.evaluate(() => document.fonts.check('15px "IBM Plex Sans"'))).toBe(true);
  expect(fonts.length).toBeGreaterThan(0);
  for (const url of fonts) expect(new URL(url).pathname).toMatch(/^\/admin\/fonts\/IBMPlexSans/);
});
