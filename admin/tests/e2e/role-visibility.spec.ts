// 004 US4 independent test (SC-002): each role sees only what it can use. No lock mark
// anywhere, no Look page below the superadmin, no brand or theme group, and the hidden pages'
// addresses show "not allowed". Read-only roles keep their read-only view of real data.
import type { Page } from '@playwright/test';
import { expect, login_as, test } from './fixtures';

/** Pages where locked rows used to show. */
const PAGES = ['settings/missed_call', 'settings/ticket', 'ticket', 'kiosk', 'texts', 'voice'];

async function no_lock(page: Page, where: string): Promise<void> {
  await expect(page.locator('main'), where).toBeVisible();
  await expect(page.locator('main').getByText('🔒'), where).toHaveCount(0);
  await expect(page.locator('main').getByText(/super-administrateur|superadmin/i), where).toHaveCount(0);
}

test.describe('004 US4 role visibility', () => {
  test('a bank admin sees no look and no lock', async ({ page }) => {
    await login_as(page, 'admin', 'settings?branch=1');
    await expect(page.locator('nav [data-route="/branding"]')).toHaveCount(0);
    await expect(page.locator('nav [data-route="/branding/library"]')).toBeVisible();
    await expect(page.locator('[data-group]').first()).toBeVisible();
    await expect(page.locator('[data-group="brand"], [data-group="theme"]')).toHaveCount(0);
    await expect(page.locator('main')).not.toContainText(/Dégradé|Couleur principale/);

    for (const path of PAGES) {
      await page.goto(`${path}?branch=1`);
      await no_lock(page, path);
      await expect(page.locator('[data-setting="ticket.logo"], [data-setting^="theme."], [data-setting^="brand."]'), path).toHaveCount(0);
    }
    for (const path of ['branding', 'settings/brand', 'settings/theme']) {
      await page.goto(`${path}?branch=1`);
      await expect(page.getByTestId('not-allowed'), path).toBeVisible();
    }

    // A TV's own settings: only those a bank admin may change, none locked.
    await page.goto('displays?branch=1');
    await page.getByTestId('edit').first().click();
    await expect(page.locator('[data-override]').first()).toBeVisible();
    await expect(page.locator('[data-override^="theme."]')).toHaveCount(0);
    await expect(page.getByRole('dialog').getByText('🔒')).toHaveCount(0);
  });

  test('a viewer keeps a read-only view of the settings a bank admin edits', async ({ page }) => {
    await login_as(page, 'viewer', 'settings?branch=1');
    await expect(page.locator('[data-group="missed_call"]')).toBeVisible();
    await expect(page.locator('[data-group="brand"], [data-group="theme"]')).toHaveCount(0);
    await page.goto('settings/missed_call?branch=1');
    await expect(page.getByTestId('settings-readonly')).toBeVisible();
    // Values as text: nothing on the page looks like it can be changed (the level can be picked).
    await expect(page.locator('[data-testid=setting-value][data-name="missed_call.policy"]')).not.toBeEmpty();
    await expect(page.getByTestId('settings-form').locator('input, select, textarea, button')).toHaveCount(0);
    await page.goto('texts?branch=1');
    await expect(page.getByTestId('text-current').first()).toBeVisible();
    await expect(page.getByTestId('texts-form').locator('input, select, textarea, button')).toHaveCount(0);
    await no_lock(page, 'viewer settings');
  });

  test('the superadmin sees everything, with no lock either', async ({ page }) => {
    await login_as(page, 'super', 'settings?branch=1');
    await expect(page.locator('nav [data-route="/branding"]')).toBeVisible();
    await expect(page.locator('[data-group="missed_call"]')).toBeVisible();
    // The look, the TV, the kiosk and the ticket are on their own pages, not here a second time.
    await expect(page.locator('[data-group="brand"], [data-group="theme"], [data-group="kiosk"], [data-group="ticket"], [data-group="display"], [data-group="exchange"], [data-group="announcement"]')).toHaveCount(0);
    for (const group of ['follow', 'customer', 'configure']) await expect(page.locator(`[data-menu-group="${group}"]`)).toBeVisible();
    await expect(page.locator('nav [data-route="/branding/library"]')).toHaveCount(0);
    await page.goto('branding/library?branch=1');
    await expect(page.locator('nav [data-route="/branding"]')).toHaveAttribute('aria-current', 'page');
    await page.goto('playlists?branch=1');
    await expect(page.locator('nav [data-route="/displays"]')).toHaveAttribute('aria-current', 'page');
    await page.goto('ticket?branch=1');
    await expect(page.locator('nav [data-route="/kiosk"]')).toHaveAttribute('aria-current', 'page');
    await expect(page.locator('[name="ticket.logo"]')).toBeEnabled();
    await no_lock(page, 'super ticket');
    await page.goto('branding?branch=1');
    await expect(page.locator('[name="theme.gradient"]')).toBeEnabled();
    await expect(page.locator('nav.tabs')).toBeVisible();
  });
});
