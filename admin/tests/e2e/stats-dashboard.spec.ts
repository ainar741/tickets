// 004 US5: the statistics page as a dashboard. Times read as minutes and seconds, every figure
// shows its change against the period before, and the chart gives its values on hover.
import { period_bounds, preset_period, previous_period, change_percent } from '../../src/lib/stats/query';
import { api_of, expect, login_as, test } from './fixtures';

const TZ = 'Africa/Algiers';
const FIGURES = ['issued', 'served', 'missed', 'cancelled', 'transferred', 'avg_wait_sec', 'p90_wait_sec', 'max_wait_sec', 'avg_service_sec'];
const DURATION = /^(\d+\s?h \d\d\s?min|\d+\s?min( \d\d\s?s)?|\d+\s?s)$/;

test('every figure has its change from the period before, and no time shows as raw seconds', async ({ page }) => {
  await login_as(page, 'manager');
  const api = api_of(page);
  const now = Date.parse((await (await api.get('/health')).json()).server_time);
  const period = preset_period('last7', now, TZ);
  const summary = async (p: typeof period) => (await api.get(`/stats/summary?${new URLSearchParams({ ...period_bounds(p, TZ), branch_id: '1' })}`)).json();
  const [current, previous] = [await summary(period), await summary(previous_period(period))];
  expect(previous.issued).toBeGreaterThan(0);

  await page.goto('stats?branch=1');
  for (const f of FIGURES) {
    const card = page.locator(`[data-testid=stats-summary] [data-figure=${f}]`);
    const change = change_percent(current[f], previous[f]);
    await expect(card.getByTestId('stats-change'), f).toHaveAttribute('data-change', String(change ?? ''));
    await expect(card.getByTestId('stats-change'), f).toContainText(change === null ? '—' : /%/);
    if (f.endsWith('_sec')) await expect(card.locator('.value'), f).toHaveText(DURATION);
  }
  for (const cell of await page.locator('[data-testid=stats-breakdown] tbody td:nth-child(n+5)').allInnerTexts()) if (cell !== '—') expect(cell).toMatch(DURATION);

  // The bars and the waiting chart speak in durations too.
  await page.locator('select[name=bar_metric]').selectOption('avg_wait_sec');
  for (const value of await page.locator('[data-testid=stats-breakdown] [data-bar] .value').allInnerTexts()) if (value !== '—') expect(value).toMatch(DURATION);
  await expect(page.getByTestId('stats-chart')).toHaveAttribute('data-metric', 'avg_wait_sec');

  // Hovering the issued/served chart shows both values of the day; so do the arrow keys.
  const chart = page.getByTestId('stats-volume').locator('svg[role=img]');
  await chart.hover();
  const tip = page.getByTestId('stats-volume').getByTestId('chart-tooltip');
  await expect(tip.locator('strong')).toHaveCount(2);
  await page.mouse.move(0, 0);
  await expect(tip).toHaveCount(0);
  await chart.focus();
  await page.keyboard.press('ArrowRight');
  const first_row = page.getByTestId('stats-volume').locator('tbody tr').first().locator('td');
  await expect(tip.locator('strong').first()).toHaveText((await first_row.nth(1).textContent())!);

  // Each service's share adds up to the tickets issued.
  const values = await page.getByTestId('donut').locator('li .value').allInnerTexts();
  expect(values.reduce((s, v) => s + Number(v.replace(/\D/g, '')), 0)).toBe(current.issued);
});

test('without tickets in the period before, the change is a dash', async ({ page }) => {
  await login_as(page, 'manager');
  await page.route('**/stats/summary?*', async (route) => {
    const from = new URL(route.request().url()).searchParams.get('from')!;
    const res = await route.fetch();
    const body = await res.json();
    // The earlier of the two periods has nothing.
    if (Date.parse(from) < Date.now() - 10 * 86_400_000) for (const f of FIGURES) body[f] = f.endsWith('_sec') ? null : 0;
    await route.fulfill({ response: res, json: body });
  });
  await page.goto('stats?branch=1');
  await expect(page.getByTestId('stats-change')).toHaveCount(FIGURES.length);
  for (const c of await page.getByTestId('stats-change').all()) await expect(c).toContainText('—');
});
