<script lang="ts">
  // Statistics (US10, FR-034, FR-035; dashboard of 004 US5): key figures with their change from
  // the period before, tickets issued and served over time, the waiting time (or another figure)
  // over time, each service's share and a breakdown, for a period of the selected branch, or of every branch the user reaches (`?scope=all`). Dates
  // are days in the branch timezone; "today" comes from the server clock (R7). The figures
  // are the server's (/stats/*); a period without tickets says so instead of showing zeros.
  // Per-agent figures are offered to bank admins only; the server also leaves the agent
  // column out of their exports.
  import { goto } from '$app/navigation';
  import { base } from '$app/paths';
  import { page } from '$app/state';
  import { api, call } from '$lib/api/client';
  import { is_abort } from '$lib/api/errors';
  import type { stats_breakdown_row, stats_series, stats_summary } from '$lib/api/types';
  import { session } from '$lib/auth/session.svelte';
  import BarChart from '$lib/charts/BarChart.svelte';
  import DonutChart from '$lib/charts/DonutChart.svelte';
  import LineChart from '$lib/charts/LineChart.svelte';
  import { i18n, localized, t } from '$lib/i18n/index.svelte';
  import { describe_error } from '$lib/setup/text';
  import {
    base_params,
    breakdowns_for,
    change_percent,
    change_tone,
    export_file_name,
    interval_for,
    is_duration_metric,
    is_empty,
    MAX_DAYS,
    METRICS,
    period_days,
    period_problem,
    pick_breakdown,
    preset_of,
    preset_period,
    previous_period,
    PRESETS,
    type breakdown_by,
    type export_format,
    type metric_t,
    type preset_t,
    type stats_query,
  } from '$lib/stats/query';
  import { format_day_month, format_duration, format_time, locale } from '$lib/time/format';
  import { server_clock } from '$lib/time/server_clock';
  import Button from '$lib/ui/Button.svelte';
  import Icon, { type icon_name } from '$lib/ui/Icon.svelte';
  import Table, { type column } from '$lib/ui/Table.svelte';
  import { toasts } from '$lib/ui/toast.svelte';

  // ------------------------------------------------------------------ what is asked

  const time_zone = $derived(session.selected_branch?.timezone ?? session.branches[0]?.timezone ?? 'UTC');
  const several = $derived(session.branches.length > 1);
  const all_branches = $derived(several && page.url.searchParams.get('scope') === 'all');

  // Last 7 days by default, taken once from the server clock.
  let from = $state('');
  let to = $state('');
  {
    const p = preset_period('last7', server_clock.now(), session.selected_branch?.timezone ?? session.branches[0]?.timezone ?? 'UTC');
    from = p.from;
    to = p.to;
  }
  const period = $derived({ from, to });
  const problem = $derived(period_problem(period));
  const preset = $derived(problem ? null : preset_of(period, server_clock.now(), time_zone));

  let metric = $state<metric_t>('avg_wait_sec');
  let bar_metric = $state<metric_t>('issued');
  let wanted_by = $state<breakdown_by | null>(null);
  const offered = $derived(breakdowns_for(session.user?.role, all_branches));
  const by = $derived(pick_breakdown(wanted_by, offered));
  let format = $state<export_format>('xlsx');

  const query = $derived<stats_query | null>(
    problem || (!all_branches && !session.selected_branch_id) ? null : { period, branch_id: all_branches ? null : session.selected_branch_id, time_zone },
  );
  const interval = $derived(interval_for(period));

  function choose_preset(p: preset_t | 'custom') {
    if (p === 'custom') return;
    const next = preset_period(p, server_clock.now(), time_zone);
    from = next.from;
    to = next.to;
  }

  function choose_scope(scope: string) {
    const q = new URLSearchParams(page.url.searchParams);
    if (scope === 'all') q.set('scope', 'all');
    else q.delete('scope');
    const s = q.toString();
    void goto(`${base}/stats${s ? `?${s}` : ''}`, { replaceState: true, keepFocus: true, noScroll: true });
  }

  // ------------------------------------------------------------------ server answers

  let summary = $state<stats_summary | null>(null);
  /** The period before, to compare with; null while unknown (the cards then show no change). */
  let previous = $state<stats_summary | null>(null);
  let series = $state<stats_series | null>(null);
  /** Tickets issued and served over time. */
  let volume = $state<[stats_series, stats_series] | null>(null);
  let by_service = $state<stats_breakdown_row[] | null>(null);
  let rows = $state<stats_breakdown_row[] | null>(null);
  let rows_by = $state<breakdown_by | null>(null);
  let load_error = $state<string | null>(null);
  let retries = $state(0);

  /** Run one `/stats/*` read; a newer one aborts it (its answer is dropped). */
  function read<D>(run: (signal: AbortSignal) => Promise<D>, done: (d: D) => void, failed: (e: unknown) => void = (e) => (load_error = describe_error(e))): () => void {
    const ctrl = new AbortController();
    run(ctrl.signal).then(
      (d) => {
        if (!ctrl.signal.aborted) done(d);
      },
      (e) => {
        if (!is_abort(e) && !ctrl.signal.aborted) failed(e);
      },
    );
    return () => ctrl.abort();
  }

  $effect(() => {
    void retries;
    if (!query) return;
    const params = base_params(query);
    summary = null;
    load_error = null;
    return read((signal) => call(api.GET('/stats/summary', { params: { query: params }, signal })), (d) => (summary = d));
  });

  // The same figures for the period before, at the same time. Without them the page still works.
  $effect(() => {
    void retries;
    previous = null;
    if (!query) return;
    const params = base_params({ ...query, period: previous_period(query.period) });
    return read((signal) => call(api.GET('/stats/summary', { params: { query: params }, signal }), { quiet: true }), (d) => (previous = d), () => {});
  });

  $effect(() => {
    void retries;
    if (!query) return;
    const params = { ...base_params(query), interval: interval_for(query.period) };
    const one = (metric: metric_t, signal: AbortSignal) => call(api.GET('/stats/timeseries', { params: { query: { ...params, metric } }, signal }));
    return read((signal) => Promise.all([one('issued', signal), one('served', signal)]), (d) => (volume = d));
  });

  $effect(() => {
    void retries;
    if (!query) return;
    const params = { ...base_params(query), by: 'service' as const };
    return read((signal) => call(api.GET('/stats/breakdown', { params: { query: params }, signal })), (d) => (by_service = d.items));
  });

  $effect(() => {
    void retries;
    if (!query) return;
    const params = { ...base_params(query), metric, interval: interval_for(query.period) };
    return read((signal) => call(api.GET('/stats/timeseries', { params: { query: params }, signal })), (d) => (series = d));
  });

  $effect(() => {
    void retries;
    if (!query) return;
    const params = { ...base_params(query), by };
    const asked = by;
    return read(
      (signal) => call(api.GET('/stats/breakdown', { params: { query: params }, signal })),
      (d) => {
        rows = d.items;
        rows_by = asked;
      },
    );
  });

  // Branch and service names in the interface language (the server's labels are French).
  let service_names = $state<Map<string, string>>(new Map());
  $effect(() => {
    void call(api.GET('/services')).then(
      (r) => (service_names = new Map(r.items.map((s) => [String(s.id), localized(s.name)]))),
      () => {},
    );
  });
  function row_label(r: stats_breakdown_row, kind: breakdown_by): string {
    if (kind === 'branch') {
      const b = session.branches.find((x) => String(x.id) === r.key);
      if (b) return localized(b.name);
    }
    if (kind === 'service') return service_names.get(r.key) ?? r.label;
    return r.label;
  }

  // ------------------------------------------------------------------ display

  type figure = Exclude<keyof stats_summary, 'from' | 'to' | 'branch_id'>;
  const days = $derived(problem ? 1 : period_days(period));
  const empty = $derived(summary !== null && is_empty(summary));
  const number_format = $derived(new Intl.NumberFormat(locale(i18n.lang)));
  const show = (v: number | null | undefined, duration: boolean) => (v == null ? '—' : duration ? format_duration(v, i18n.lang, true) : number_format.format(v));

  /** The figures staff look at first, then the details. */
  const FIGURES: readonly (readonly { key: figure; icon: icon_name }[])[] = [
    [
      { key: 'issued', icon: 'ticket' },
      { key: 'served', icon: 'check' },
      { key: 'avg_wait_sec', icon: 'wait' },
      { key: 'avg_service_sec', icon: 'service' },
    ],
    [
      { key: 'missed', icon: 'missed' },
      { key: 'cancelled', icon: 'cancelled' },
      { key: 'transferred', icon: 'transferred' },
      { key: 'p90_wait_sec', icon: 'clock' },
      { key: 'max_wait_sec', icon: 'max' },
    ],
  ];
  const percent_format = $derived(new Intl.NumberFormat(locale(i18n.lang), { style: 'percent', signDisplay: 'exceptZero' }));
  const change_text = (change: number | null) => (change === null ? '—' : percent_format.format(change / 100));

  const format_x = (iso: string) => (interval === 'hour' ? format_time(iso, time_zone, i18n.lang) : format_day_month(iso, time_zone, i18n.lang));
  const format_of = (m: metric_t) => (v: number) => show(v, is_duration_metric(m));
  const x_label = $derived(t(interval === 'hour' ? 'stats.hour' : 'stats.day'));
  const volume_ready = $derived(volume !== null && volume[0].interval === interval);
  const series_ready = $derived(series !== null && series.metric === metric && series.interval === interval);

  type row = stats_breakdown_row & { name: string };
  const shown_rows = $derived.by<row[]>(() => {
    if (!rows || !rows_by) return [];
    const list = rows.map((r) => ({ ...r, name: row_label(r, rows_by!) }));
    // Hours stay in clock order; everything else, the busiest first.
    return rows_by === 'hourOfDay' ? list : list.sort((a, b) => b.issued - a.issued);
  });

  const columns: column<row>[] = $derived([
    { key: 'name', label: t(`stats.by.${rows_by ?? by}`), sort_value: (r) => r.name, cell: name_cell },
    { key: 'issued', label: t('stats.figure.issued'), sort_value: (r) => r.issued, cell: issued_cell, align: 'end' },
    { key: 'served', label: t('stats.figure.served'), sort_value: (r) => r.served, cell: served_cell, align: 'end' },
    { key: 'missed', label: t('stats.figure.missed'), sort_value: (r) => r.missed, cell: missed_cell, align: 'end' },
    { key: 'avg_wait_sec', label: t('stats.figure.avg_wait_sec'), sort_value: (r) => r.avg_wait_sec, cell: wait_cell, align: 'end' },
    { key: 'avg_service_sec', label: t('stats.figure.avg_service_sec'), sort_value: (r) => r.avg_service_sec, cell: service_cell, align: 'end' },
  ]);

  // ------------------------------------------------------------------ export

  let exporting = $state(false);
  async function export_file() {
    if (!query) return;
    exporting = true;
    const name = export_file_name(query.period, format);
    try {
      const blob = await call(api.GET('/stats/export', { params: { query: { ...base_params(query), format } }, parseAs: 'blob' }));
      const url = URL.createObjectURL(blob as Blob);
      const a = document.createElement('a');
      a.href = url;
      a.download = name;
      document.body.append(a);
      a.click();
      a.remove();
      setTimeout(() => URL.revokeObjectURL(url), 10_000);
    } catch (e) {
      toasts.push('error', describe_error(e));
    } finally {
      exporting = false;
    }
  }
</script>

{#snippet name_cell(r: row)}<bdi>{r.name}</bdi>{/snippet}
{#snippet issued_cell(r: row)}<span class="num">{show(r.issued, false)}</span>{/snippet}
{#snippet served_cell(r: row)}<span class="num">{show(r.served, false)}</span>{/snippet}
{#snippet missed_cell(r: row)}<span class="num">{show(r.missed, false)}</span>{/snippet}
{#snippet wait_cell(r: row)}<span class="measure">{show(r.avg_wait_sec, true)}</span>{/snippet}
{#snippet service_cell(r: row)}<span class="measure">{show(r.avg_service_sec, true)}</span>{/snippet}

{#snippet card({ key, icon }: { key: figure; icon: icon_name }, main: boolean)}
  {@const change = change_percent(summary?.[key], previous?.[key])}
  {@const tone = change_tone(key, change)}
  <div class="card figure" class:main data-figure={key} data-value={summary?.[key] ?? ''}>
    <dt><span class="icon"><Icon name={icon} size={main ? '1.35rem' : '1.05rem'} /></span>{t(`stats.figure.${key}`)}</dt>
    <dd class="measure value">{show(summary?.[key], is_duration_metric(key))}</dd>
    <dd class="change {tone}" data-testid="stats-change" data-change={change ?? ''} data-tone={tone} title={t('stats.change.title', { count: days })}>
      {#if change !== null}<Icon name={change > 0 ? 'up' : change < 0 ? 'down' : 'equal'} size="1rem" />{/if}<span class="num">{change_text(change)}</span>
      {#if main}<span class="muted versus">{t('stats.change.versus', { count: days })}</span>{/if}
    </dd>
  </div>
{/snippet}

<h1>{t('nav.stats')}</h1>
<p class="muted intro">{t('stats.intro')}</p>

<form class="filters" onsubmit={(e) => e.preventDefault()} aria-label={t('stats.period')}>
  {#if several}
    <label>
      <span>{t('stats.scope')}</span>
      <select name="scope" value={all_branches ? 'all' : 'branch'} onchange={(e) => choose_scope(e.currentTarget.value)}>
        <option value="branch">{localized(session.selected_branch?.name)}</option>
        <option value="all">{t('stats.scope.all')}</option>
      </select>
    </label>
  {/if}
  <label>
    <span>{t('stats.preset')}</span>
    <select name="preset" value={preset ?? 'custom'} onchange={(e) => choose_preset(e.currentTarget.value as preset_t | 'custom')}>
      {#each PRESETS as p (p)}<option value={p}>{t(`stats.preset.${p}`)}</option>{/each}
      <option value="custom" disabled={preset !== null}>{t('stats.preset.custom')}</option>
    </select>
  </label>
  <label>
    <span>{t('stats.from')}</span>
    <input type="date" name="from" bind:value={from} max={to || undefined} aria-invalid={problem ? 'true' : undefined} aria-describedby={problem ? 'period-error' : undefined} />
  </label>
  <label>
    <span>{t('stats.to')}</span>
    <input type="date" name="to" bind:value={to} min={from || undefined} aria-invalid={problem ? 'true' : undefined} aria-describedby={problem ? 'period-error' : undefined} />
  </label>
  <div class="export" role="group" aria-label={t('stats.export.title')} title={t('stats.export.body')}>
    <label>
      <span>{t('stats.export.format')}</span>
      <select name="format" bind:value={format}>
        <option value="xlsx">{t('stats.export.xlsx')}</option>
        <option value="csv">{t('stats.export.csv')}</option>
      </select>
    </label>
    <Button variant="primary" data-testid="stats-export" busy={exporting} disabled={!query || !summary || empty} onclick={export_file}><Icon name="download" />{t('stats.export.action')}</Button>
  </div>
  {#if problem}
    <p class="error" id="period-error" role="alert" data-testid="stats-period-error">{t(`stats.problem.${problem}`, { max: MAX_DAYS })}</p>
  {/if}
</form>

{#if problem}
  <!-- nothing to ask until the period is right -->
{:else if load_error}
  <p class="alert-error" role="alert">{load_error} <Button onclick={() => retries++}>{t('common.retry')}</Button></p>
{:else if !summary}
  <p class="muted" aria-live="polite">{t('common.loading')}</p>
{:else if empty}
  <section class="card empty" data-testid="stats-empty">
    <h2>{t('stats.empty.title')}</h2>
    <p class="muted">{t('stats.empty.body')}</p>
  </section>
{:else}
  <section aria-labelledby="figures-title">
    <h2 id="figures-title" class="visually-hidden">{t('stats.figures')}</h2>
    <dl data-testid="stats-summary">
      {#each FIGURES as group, g (g)}
        <div class="figures" class:details={g > 0}>
          {#each group as f (f.key)}{@render card(f, g === 0)}{/each}
        </div>
      {/each}
    </dl>
  </section>

  <div class="charts">
    <section class="card" aria-labelledby="volume-title">
      <div class="block-bar"><h2 id="volume-title">{t('stats.volume.title')}</h2></div>
      {#if volume_ready && volume}
        <div data-testid="stats-volume" data-interval={volume[0].interval}>
          <LineChart series={volume.map((v) => ({ label: t(`stats.figure.${v.metric}`), points: v.points }))} label={t('stats.volume.title')} {x_label} {format_x} format_y={format_of('issued')} />
        </div>
      {:else}
        <p class="muted">{t('common.loading')}</p>
      {/if}
    </section>

    <section class="card share" aria-labelledby="share-title">
      <div class="block-bar"><h2 id="share-title">{t('stats.share.title')}</h2></div>
      {#if by_service}
        <DonutChart rows={by_service.map((r) => ({ key: r.key, label: row_label(r, 'service'), value: r.issued }))} label={t('stats.share.title')} other={t('stats.share.other')} total_label={t('stats.figure.issued')} format={format_of('issued')} />
      {:else}
        <p class="muted">{t('common.loading')}</p>
      {/if}
    </section>
  </div>

  <section class="card block" aria-labelledby="chart-title">
    <div class="block-bar">
      <h2 id="chart-title">{t('stats.chart.title')}</h2>
      <label>
        <span class="visually-hidden">{t('stats.metric')}</span>
        <select name="metric" bind:value={metric}>
          {#each METRICS as m (m)}<option value={m}>{t(`stats.figure.${m}`)}</option>{/each}
        </select>
      </label>
    </div>
    {#if series_ready && series}
      <div data-testid="stats-chart" data-metric={series.metric} data-interval={series.interval}>
        <LineChart series={[{ label: t(`stats.figure.${series.metric}`), points: series.points }]} label={t(`stats.figure.${series.metric}`)} {x_label} unit={is_duration_metric(series.metric) ? 60 : 1} color={2} {format_x} format_y={format_of(series.metric)} />
      </div>
    {:else}
      <p class="muted">{t('common.loading')}</p>
    {/if}
  </section>

  <section class="card block" aria-labelledby="breakdown-title">
    <div class="block-bar">
      <h2 id="breakdown-title">{t('stats.breakdown.title')}</h2>
      <label>
        <span class="visually-hidden">{t('stats.metric')}</span>
        <select name="bar_metric" bind:value={bar_metric}>
          {#each METRICS as m (m)}<option value={m}>{t(`stats.figure.${m}`)}</option>{/each}
        </select>
      </label>
      <label class="by">
        <span>{t('stats.by')}</span>
        <select name="by" value={by} onchange={(e) => (wanted_by = e.currentTarget.value as breakdown_by)}>
          {#each offered as b (b)}<option value={b}>{t(`stats.by.${b}`)}</option>{/each}
        </select>
      </label>
    </div>
    {#if rows && rows_by === by}
      <div data-testid="stats-breakdown" data-by={rows_by}>
        <BarChart rows={shown_rows.map((r) => ({ key: r.key, label: r.name, value: r[bar_metric] }))} label={t(`stats.figure.${bar_metric}`)} format={format_of(bar_metric)} />
        <div class="table">
          <Table rows={shown_rows} {columns} row_key={(r) => r.key} caption={t('stats.breakdown.title')} empty={t('stats.breakdown.none')} />
        </div>
      </div>
    {:else}
      <p class="muted">{t('common.loading')}</p>
    {/if}
  </section>
{/if}

<style>
  .intro {
    margin-block: -0.6rem 1rem;
  }
  .filters {
    display: flex;
    flex-wrap: wrap;
    align-items: end;
    gap: 0.6rem 1rem;
    margin-block-end: 1.25rem;
  }
  label {
    display: flex;
    flex-direction: column;
    gap: 0.2rem;
    font-size: 0.85rem;
  }
  select,
  input {
    font-size: 0.95rem;
  }
  .filters input {
    inline-size: 10rem;
  }
  .filters .error {
    flex-basis: 100%;
    margin: 0;
  }
  .error {
    color: var(--danger);
  }
  .export {
    display: flex;
    align-items: end;
    gap: 0.6rem;
    margin-inline-start: auto;
  }
  dl,
  dd {
    margin: 0;
  }
  .figures {
    display: grid;
    grid-template-columns: repeat(4, 1fr);
    gap: var(--gap);
    margin-block-end: var(--gap);
  }
  .details {
    grid-template-columns: repeat(5, 1fr);
  }
  .figure {
    display: flex;
    flex-wrap: wrap;
    align-content: space-between;
    align-items: baseline;
    justify-content: space-between;
    gap: 0.3rem 0.5rem;
    padding: 0.8rem 1rem;
  }
  .figure dt {
    flex-basis: 100%;
    display: flex;
    align-items: center;
    gap: 0.55rem;
    font-size: 0.88rem;
    color: var(--text-muted);
  }
  .icon {
    display: inline-flex;
    color: var(--mark);
  }
  .value {
    font-size: 1.25rem;
    font-weight: 600;
    line-height: 1.2;
    white-space: nowrap;
  }
  .main {
    padding: 1.1rem;
  }
  .main .icon {
    padding: 0.5rem;
    border-radius: 10px;
    background: var(--surface-2);
  }
  .main .value {
    font-size: 2rem;
  }
  .change {
    flex-basis: 100%;
    display: flex;
    flex-wrap: wrap;
    align-items: center;
    gap: 0.3rem;
    font-size: 0.88rem;
    font-weight: 600;
    color: var(--text-muted);
  }
  .change.good {
    color: var(--success);
  }
  .change.bad {
    color: var(--danger);
  }
  .versus {
    font-weight: 400;
  }
  .charts {
    display: grid;
    grid-template-columns: minmax(0, 2fr) minmax(17rem, 1fr);
    gap: var(--gap);
    margin-block-end: var(--gap);
  }
  .block {
    margin-block-end: var(--gap);
  }
  .block-bar {
    display: flex;
    align-items: center;
    gap: 1rem;
    margin-block-end: 0.75rem;
  }
  .block-bar h2 {
    margin: 0;
    margin-inline-end: auto;
  }
  .block-bar .by {
    flex-direction: row;
    align-items: center;
    gap: 0.5rem;
  }
  .table {
    margin-block-start: 1.25rem;
  }
  .empty h2 {
    margin-block-end: 0.4rem;
  }
  .empty p {
    margin: 0;
  }
</style>
