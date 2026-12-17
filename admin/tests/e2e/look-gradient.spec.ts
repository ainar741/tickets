// 004 US1 independent test: as `super`, the Look page edits the gradient and glass settings, the
// kiosk and TV previews follow the edits before saving, and saving reaches a connected TV. With
// the defaults, no preview shows a gradient. The database is reset before each test.
import { expect, login_as, open_live, test } from './fixtures';

const NEW_KEYS = ['theme.gradient', 'theme.gradient_angle', 'theme.background_end', 'theme.primary_end', 'theme.glass', 'theme.text_on_danger'];

test.describe('004 US1 gradient and glass', () => {
  test('super sets a linear gradient; previews follow; a TV receives it', async ({ page }) => {
    const tv = await open_live('display', 1, { display_key: 'tv-004-us1' });
    try {
      await login_as(page, 'super', 'branding?branch=1');
      await expect(page.getByTestId('settings-form')).toBeVisible();

      // The defaults: no gradient anywhere. The end colours and the angle wait for a gradient.
      await expect(page.locator('[name="theme.gradient"]')).toHaveValue('none');
      for (const key of ['theme.glass', 'theme.text_on_danger']) await expect(page.locator(`[name="${key}"]`)).toBeVisible();
      for (const key of ['theme.gradient_angle', 'theme.background_end', 'theme.primary_end']) await expect(page.locator(`[name="${key}"]`)).toBeHidden();
      for (const preview of ['tv-preview', 'kiosk-preview']) {
        await expect(page.getByTestId(preview)).toHaveAttribute('data-gradient', 'none');
        await expect(page.getByTestId(preview)).not.toHaveCSS('background-image', /gradient/);
      }

      // A linear gradient: the six fields show, and both previews draw it before saving.
      await page.locator('[name="theme.gradient"]').selectOption('linear');
      for (const key of NEW_KEYS) await expect(page.locator(`[name="${key}"]`)).toBeVisible();
      await page.locator('[name="theme.background_end"]').fill('#0D3B1C');
      await page.locator('[name="theme.primary_end"]').fill('#2A5E10');
      await page.locator('[name="theme.gradient_angle"]').fill('90');
      for (const preview of ['tv-preview', 'kiosk-preview']) {
        await expect(page.getByTestId(preview)).toHaveAttribute('data-gradient', 'linear');
        await expect(page.getByTestId(preview)).toHaveCSS('background-image', /linear-gradient\(90deg, rgb\(6, 30, 72\), rgb\(13, 59, 28\)\)/);
      }
      await expect(page.getByTestId('tv-call')).toHaveCSS('background-image', /linear-gradient\(90deg, rgb\(11, 61, 145\), rgb\(42, 94, 16\)\)/);
      await expect(page.getByTestId('kiosk-header')).toHaveCSS('background-image', /linear-gradient/);

      // Glass off: the cards are solid.
      await page.locator('[name="theme.glass"]').uncheck();
      await expect(page.getByTestId('tv-preview')).not.toHaveClass(/glass/);

      // An end colour too close to the text: a warning for that pair only.
      await page.locator('[name="theme.background_end"]').fill('#F0F0F0');
      await expect(page.locator('[data-testid=contrast-warning][data-pair="theme.text/theme.background_end"]')).toBeVisible();
      await page.locator('[name="theme.background_end"]').fill('#0D3B1C');
      await expect(page.getByTestId('contrast-warning')).toHaveCount(0);

      await page.getByTestId('settings-save').click();
      const live = await tv.until((l) => l.settings['theme.gradient'] === 'linear', 2000);
      expect(live.settings).toMatchObject({
        'theme.gradient': 'linear',
        'theme.gradient_angle': 90,
        'theme.background_end': '#0D3B1C',
        'theme.primary_end': '#2A5E10',
        'theme.glass': false,
        'theme.text_on_danger': '#FFFFFF',
      });
      await expect(page.getByTestId('setting-edited')).toHaveCount(0);
    } finally {
      tv.close();
    }
  });

  test('super starts from a ready-made palette, adjusts it and saves', async ({ page }) => {
    const tv = await open_live('display', 1, { display_key: 'tv-004-palette' });
    try {
      await login_as(page, 'super', 'branding?branch=1');
      const choice = (id: string) => page.locator(`[data-palette="${id}"]`);
      await expect(choice('neutral')).toHaveAttribute('aria-pressed', 'true');

      // One click: the fields and the previews follow, nothing is saved yet.
      await choice('lagoon').click();
      await expect(choice('lagoon')).toHaveAttribute('aria-pressed', 'true');
      await expect(page.locator('[name="theme.background_end"]')).toHaveValue('#0A3F4A');
      await expect(page.getByTestId('tv-preview')).toHaveCSS('background-image', /linear-gradient\(135deg, rgb\(4, 34, 43\), rgb\(10, 63, 74\)\)/);
      await expect(page.getByTestId('contrast-warning')).toHaveCount(0);
      expect((await tv.live()).settings['theme.gradient']).toBe('none');

      // Cancel goes back to the saved look.
      await page.getByTestId('settings-cancel').click();
      await expect(choice('neutral')).toHaveAttribute('aria-pressed', 'true');

      // A colour changed by hand: no palette is marked any more, and the mix is what gets saved.
      await choice('light').click();
      await page.locator('[name="theme.accent"]').fill('#5B2A86');
      await expect(page.locator('[data-palette][aria-pressed="true"]')).toHaveCount(0);
      await page.getByTestId('settings-save').click();
      const live = await tv.until((l) => l.settings['theme.background'] === '#FFFFFF', 2000);
      expect(live.settings).toMatchObject({ 'theme.accent': '#5B2A86', 'theme.text': '#1E2A38', 'theme.gradient': 'none' });
    } finally {
      tv.close();
    }
  });
});
