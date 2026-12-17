<script lang="ts">
  // One or two figures over time as areas (research R15, 004 R11): hand-written SVG drawn at the
  // width it has on screen, axis labels from the caller (Intl), time from right to left in
  // Arabic. A missing value breaks the line instead of drawing a zero. The crosshair snaps to
  // the nearest time and shows every figure there (pointer, or arrow keys when focused); the
  // same numbers are available as a table.
  import { i18n, t } from '$lib/i18n/index.svelte';
  import { label_indexes, nearest_index, nice_ticks, segments, values_at, type chart_series } from './scale';

  interface props {
    /** One or two; the first gives the times. */
    series: chart_series[];
    /** Name of the chart for screen readers */
    label: string;
    /** Label of a point's time (axis, tooltip and table) */
    format_x: (t: string) => string;
    /** A value as read by people (count or duration) */
    format_y: (v: number) => string;
    /** Column header of the time in the table view */
    x_label: string;
    /** Ticks in whole units of this size (60 for durations in seconds) */
    unit?: number;
    /** Number of the first series' colour (--series-N) */
    color?: number;
  }
  let { series, label, format_x, format_y, x_label, unit = 1, color = 1 }: props = $props();

  const H = 260;
  const PAD = { top: 14, bottom: 30, side: 64, end: 18 };
  const uid = $props.id();

  let shown_width = $state(0);
  const W = $derived(Math.max(320, shown_width || 760));
  const plot_w = $derived(W - PAD.side - PAD.end);
  const plot_h = H - PAD.top - PAD.bottom;

  const times = $derived((series[0]?.points ?? []).map((p) => p.t));
  const all = $derived(times.map((time) => values_at(series, time)));
  const rtl = $derived(i18n.lang === 'ar');
  const ticks = $derived(nice_ticks(Math.max(0, ...all.flat().map((v) => v.value ?? 0)), 4, unit));
  const top = $derived(ticks.at(-1)!);

  /** Inline-start edge of the plot: the value axis sits on the inline-start side. */
  const left = $derived(rtl ? PAD.end : PAD.side);
  const axis_x = $derived(rtl ? left + plot_w : left);
  /** x of time i; in Arabic the axis starts on the right. */
  const x = (i: number) => {
    const n = times.length;
    const pos = n <= 1 ? plot_w / 2 : (i * plot_w) / (n - 1);
    return rtl ? left + plot_w - pos : left + pos;
  };
  const y = (v: number) => PAD.top + plot_h - (v / top) * plot_h;

  const shapes = $derived(
    series.map((s, k) => {
      const runs = segments(all.map((v, i) => (v[k]!.value === null ? null : { i, v: v[k]!.value! })));
      return {
        label: s.label,
        color: `var(--series-${((color - 1 + k) % 4) + 1})`,
        lines: runs.map((r) => r.values.map((p) => `${x(p.i)},${y(p.v)}`).join(' ')),
        areas: runs.map((r) => {
          const first = r.values[0]!;
          const last = r.values.at(-1)!;
          return `M${x(first.i)},${y(0)} ${r.values.map((p) => `L${x(p.i)},${y(p.v)}`).join(' ')} L${x(last.i)},${y(0)}Z`;
        }),
        // A value alone between two gaps has no line: it needs its dot.
        alone: runs.filter((r) => r.values.length === 1).map((r) => r.values[0]!),
      };
    }),
  );
  const x_labels = $derived(label_indexes(times.length, Math.max(2, Math.floor(plot_w / 70))));

  // ---------------------------------------------------------------- crosshair

  let at = $state<number | null>(null);
  const hover = $derived(at !== null && at < times.length ? at : null);

  function follow(e: PointerEvent & { currentTarget: SVGSVGElement }) {
    const box = e.currentTarget.getBoundingClientRect();
    at = nearest_index(((e.clientX - box.left) / box.width) * W, times.length, left, plot_w, rtl);
  }
  function step(e: KeyboardEvent) {
    const forward = rtl ? 'ArrowLeft' : 'ArrowRight';
    const back = rtl ? 'ArrowRight' : 'ArrowLeft';
    if (e.key === 'Escape') at = null;
    else if (e.key === forward || e.key === back) {
      e.preventDefault();
      at = at === null ? 0 : Math.max(0, Math.min(times.length - 1, at + (e.key === forward ? 1 : -1)));
    }
  }
</script>

<figure class="chart">
  {#if series.length > 1}
    <ul class="legend">
      {#each shapes as s (s.label)}<li><span class="key" style:background={s.color}></span>{s.label}</li>{/each}
    </ul>
  {/if}
  <div class="plot" bind:clientWidth={shown_width}>
    <!-- svelte-ignore a11y_no_noninteractive_tabindex, a11y_no_noninteractive_element_interactions -->
    <svg viewBox="0 0 {W} {H}" height={H} role="img" aria-label={label} tabindex="0" onpointermove={follow} onpointerdown={follow} onpointerleave={() => (at = null)} onkeydown={step} onblur={() => (at = null)}>
      <defs>
        {#each shapes as s, k (s.label)}
          <linearGradient id="{uid}-{k}" x1="0" y1="0" x2="0" y2="1">
            <stop offset="0" stop-color={s.color} stop-opacity="0.3" />
            <stop offset="1" stop-color={s.color} stop-opacity="0.02" />
          </linearGradient>
        {/each}
      </defs>
      <g class="grid">
        {#each ticks as v (v)}
          <line x1={left} x2={left + plot_w} y1={y(v)} y2={y(v)} />
          <!-- Text inherits the page direction, so `end` is the side away from the plot in both. -->
          <text x={rtl ? axis_x + 10 : axis_x - 10} y={y(v)} dy="0.35em" text-anchor="end">{format_y(v)}</text>
        {/each}
      </g>
      {#each shapes as s, k (s.label)}
        {#each s.areas as d, i (i)}<path {d} fill="url(#{uid}-{k})" />{/each}
      {/each}
      {#each shapes as s (s.label)}
        {#each s.lines as pts, i (i)}<polyline class="line" points={pts} stroke={s.color} />{/each}
        {#each s.alone as p (p.i)}<circle class="dot" cx={x(p.i)} cy={y(p.v)} r="4" fill={s.color} />{/each}
      {/each}
      <g class="xaxis">
        {#each x_labels as i (i)}
          <text x={x(i)} y={H - 8} text-anchor={i === times.length - 1 && i > 0 ? 'end' : 'middle'}>{format_x(times[i]!)}</text>
        {/each}
      </g>
      {#if hover !== null}
        <line class="cross" x1={x(hover)} x2={x(hover)} y1={PAD.top} y2={PAD.top + plot_h} />
        {#each shapes as s, k (s.label)}
          {@const v = all[hover]![k]!.value}
          {#if v !== null}<circle class="dot" cx={x(hover)} cy={y(v)} r="5" fill={s.color} />{/if}
        {/each}
      {/if}
    </svg>
    {#if hover !== null}
      <!-- Beside the crosshair, on the side with more room. -->
      <div class="tip" class:before={x(hover) > W / 2} style:left="{(x(hover) / W) * 100}%" role="status" data-testid="chart-tooltip">
        <span class="num muted">{format_x(times[hover]!)}</span>
        {#each all[hover]! as v, k (v.label)}
          <span class="line-row"><span class="stroke" style:background={shapes[k]!.color}></span><strong class="measure">{v.value === null ? '—' : format_y(v.value)}</strong> <span class="muted">{v.label}</span></span>
        {/each}
      </div>
    {/if}
  </div>

  <details class="as-table">
    <summary>{t('chart.as_table')}</summary>
    <table>
      <thead><tr><th scope="col">{x_label}</th>{#each series as s (s.label)}<th scope="col">{s.label}</th>{/each}</tr></thead>
      <tbody>
        {#each times as time, i (time)}
          <tr><td class="num">{format_x(time)}</td>{#each all[i]! as v (v.label)}<td class="measure">{v.value === null ? '—' : format_y(v.value)}</td>{/each}</tr>
        {/each}
      </tbody>
    </table>
  </details>
</figure>

<style>
  .chart {
    margin: 0;
  }
  .plot {
    position: relative;
  }
  .plot > svg {
    inline-size: 100%;
    display: block;
    font-size: 12px;
    font-variant-numeric: tabular-nums;
    border-radius: var(--radius);
    touch-action: pan-y;
  }
  .grid line {
    stroke: var(--border);
  }
  text {
    fill: var(--text-muted);
  }
  .line {
    fill: none;
    stroke-width: 2;
    stroke-linejoin: round;
    stroke-linecap: round;
  }
  .dot {
    stroke: var(--surface-solid);
    stroke-width: 2;
  }
  .cross {
    stroke: var(--text-muted);
  }
  .legend {
    list-style: none;
    display: flex;
    gap: 1.25rem;
    margin: 0 0 0.5rem;
    padding: 0;
    font-size: 0.9rem;
  }
  .legend li {
    display: flex;
    align-items: center;
    gap: 0.45rem;
  }
  .key {
    inline-size: 0.75rem;
    block-size: 0.75rem;
    border-radius: 3px;
  }
  .tip {
    position: absolute;
    inset-block-start: 0.5rem;
    transform: translateX(12px);
    display: grid;
    gap: 0.15rem;
    padding: 0.5rem 0.75rem;
    font-size: 0.88rem;
    white-space: nowrap;
    pointer-events: none;
    border: 1px solid var(--border);
    border-radius: var(--radius);
    background: var(--surface-solid);
    box-shadow: var(--shadow);
  }
  .tip.before {
    transform: translateX(calc(-100% - 12px));
  }
  .line-row {
    display: flex;
    align-items: center;
    gap: 0.45rem;
  }
  .stroke {
    inline-size: 0.8rem;
    block-size: 3px;
    border-radius: 2px;
  }
  .as-table summary {
    cursor: pointer;
    color: var(--link);
    font-size: 0.9rem;
    margin-block-start: 0.4rem;
  }
  .as-table table {
    border-collapse: collapse;
    margin-block-start: 0.4rem;
  }
  .as-table th,
  .as-table td {
    padding-block: 0.2rem;
    padding-inline: 0.6rem;
    border-block-end: 1px solid var(--border);
    text-align: start;
  }
</style>
