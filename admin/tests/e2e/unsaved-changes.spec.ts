// Unsaved edits are never lost without a warning: another tab, another branch, the Back button,
// signing out, reloading, and leaving with a form dialog open.
import type { Page } from '@playwright/test';
import { expect, login_as, test } from './fixtures';

const warning = (page: Page) => page.getByRole('dialog', { name: 'Quitter sans enregistrer ?' });
const stay = (page: Page) => warning(page).getByRole('button', { name: 'Continuer la modification' }).click();
const leave = (page: Page) => warning(page).getByRole('button', { name: 'Quitter sans enregistrer' }).click();
const layout = (page: Page) => page.locator('[name="display.layout"]');
const tab = (page: Page, name: string) => page.locator('nav.tabs').getByRole('link', { name, exact: true });

async function edit_layout(page: Page): Promise<void> {
  await layout(page).selectOption('callsOnly');
  await expect(page.getByTestId('setting-edited')).toHaveCount(1);
}

test.describe('unsaved changes', () => {
  test('another tab: stay keeps the edits, leave drops them', async ({ page }) => {
    await login_as(page, 'admin', 'displays/layout?branch=1');
    await edit_layout(page);
    await tab(page, 'Publicités').click();
    await expect(warning(page)).toBeVisible();
    await stay(page);
    await expect(page).toHaveURL(/displays\/layout/);
    await expect(layout(page)).toHaveValue('callsOnly');

    await tab(page, 'Publicités').click();
    await leave(page);
    await expect(page).toHaveURL(/\/ads\?/);
    await expect(warning(page)).toBeHidden();
    await tab(page, 'Disposition').click();
    await expect(layout(page)).toHaveValue('adsLeft');
  });

  test('no warning without edits or once they are saved', async ({ page }) => {
    await login_as(page, 'admin', 'displays/layout?branch=1');
    await tab(page, 'Publicités').click();
    await expect(page).toHaveURL(/\/ads\?/);
    await tab(page, 'Disposition').click();
    await edit_layout(page);
    await page.getByTestId('settings-save').click();
    await expect(page.getByTestId('setting-edited')).toHaveCount(0);
    await tab(page, 'Publicités').click();
    await expect(page).toHaveURL(/\/ads\?/);
  });

  test('another branch: the selector goes back to the branch still open', async ({ page }) => {
    await login_as(page, 'admin', 'displays/layout?branch=1');
    await edit_layout(page);
    const branch = page.locator('select[name=branch]');
    await branch.selectOption('2');
    await expect(warning(page)).toBeVisible();
    await stay(page);
    await expect(branch).toHaveValue('1');
    await expect(layout(page)).toHaveValue('callsOnly');
    await branch.selectOption('2');
    await leave(page);
    await expect(page).toHaveURL(/branch=2/);
    await expect(branch).toHaveValue('2');
  });

  test('the Back button, on the customer texts', async ({ page }) => {
    await login_as(page, 'admin', 'live?branch=1');
    await page.locator('nav [data-route="/texts"]').click();
    const text = page.locator('[name="tv.now_serving.fr"]');
    await text.fill('Au guichet');
    await page.evaluate(() => history.back());
    await expect(warning(page)).toBeVisible();
    await stay(page);
    await expect(page).toHaveURL(/\/texts/);
    await expect(text).toHaveValue('Au guichet');
    await page.evaluate(() => history.back());
    await leave(page);
    await expect(page).toHaveURL(/\/live/);
  });

  test('signing out and reloading', async ({ page }) => {
    await login_as(page, 'admin', 'displays/layout?branch=1');
    await edit_layout(page);
    const asked = page.waitForEvent('dialog');
    const reload = page.reload({ timeout: 3000 }).catch(() => {});
    const dialog = await asked;
    expect(dialog.type()).toBe('beforeunload');
    await dialog.dismiss();
    await reload;
    await expect(layout(page)).toHaveValue('callsOnly');

    const out = page.getByRole('button', { name: 'Se déconnecter' });
    await out.click();
    await stay(page);
    await expect(layout(page)).toHaveValue('callsOnly');
    await out.click();
    await leave(page);
    await expect(page).toHaveURL(/\/login/);
  });

  test('a form dialog: its link to another page asks first', async ({ page }) => {
    await login_as(page, 'manager', 'displays?branch=1');
    await page.getByTestId('edit').first().click();
    const form = page.getByTestId('display-form');
    await form.locator('input[name=name]').fill('Nouveau nom');
    await form.getByRole('link', { name: 'Voir la disposition de l’agence' }).click();
    await stay(page);
    await expect(form.locator('input[name=name]')).toHaveValue('Nouveau nom');
    await form.getByRole('link', { name: 'Voir la disposition de l’agence' }).click();
    await leave(page);
    await expect(page).toHaveURL(/displays\/layout/);
  });
});
