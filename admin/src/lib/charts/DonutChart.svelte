<script lang="ts">
  // Shares of a total (004 R11): the four biggest parts in the bank's chart colours, the rest in
  // one neutral part. The legend beside it carries every name, number and percentage, so nothing
  // depends on telling colours apart; pointing at a part or its line shows that part in the middle.
  import { i18n } from '$lib/i18n/index.svelte';
  import { locale } from '$lib/time/format';
  import { arc_path, donut_parts } from './scale';

  interface props {
    rows: { key: string; label: string; value: number }[];
    label: string;
    /** Name of the parts folded together */
    other: string;
    /** What the total counts, under it in the middle */
    total_label: string;
    format: (v: number) => string;
  }
  let { rows, label, other, total_label, format }: props = $props();

  const parts = $derived(donut_parts(rows, 4, other));
  const total = $derived(parts.reduce((s, p) => s + p.value, 0));
  const percent = $derived(new Intl.NumberFormat(locale(i18n.lang), { style: 'percent', maximumFractionDigits: 0 }));
  const color = (i: number) => (parts[i]!.key === null ? 'var(--text-muted)' : `var(--series-${i + 1})`);
  const arcs = $derived.by(() => {
    let from = 0;
    return parts.map((p) => {
      const d = arc_path(50, 50, 48, 33, from, from + p.share);
      from += p.share;
      return d;
    });
  });

  let pointed = $state<number | null>(null);
  const focus = $derived(pointed !== null ? (parts[pointed] ?? null) : null);
</script>

<div class="donut" role="group" aria-label={label} data-testid="donut">
  <div class="ring">
    <svg viewBox="0 0 100 100" aria-hidden="true">
      {#each arcs as d, i (parts[i]!.key)}
        <path {d} fill={color(i)} class:dim={pointed !== null && pointed !== i} role="presentation" onpointerenter={() => (pointed = i)} onpointerleave={() => (pointed = null)} />
      {/each}
    </svg>
    <div class="middle">
      <strong class="measure">{format(focus?.value ?? total)}</strong>
      <small class="muted">{focus?.label ?? total_label}</small>
    </div>
  </div>
  <ul>
    {#each parts as p, i (p.key)}
      <li data-part={p.key ?? 'other'} class:pointed={pointed === i} onpointerenter={() => (pointed = i)} onpointerleave={() => (pointed = null)}>
        <span class="key" style:background={color(i)}></span>
        <bdi class="name" title={p.label}>{p.label}</bdi>
        <span class="measure value">{format(p.value)}</span>
        <strong class="num share">{percent.format(p.share)}</strong>
      </li>
    {/each}
  </ul>
</div>

<style>
  .donut {
    display: grid;
    gap: 1.25rem;
    justify-items: center;
  }
  .ring {
    position: relative;
    inline-size: 12rem;
    block-size: 12rem;
  }
  path {
    /* The gap between parts shows the card through. */
    stroke: var(--surface-solid);
    stroke-width: 1;
    transition: opacity 120ms;
  }
  .dim {
    opacity: 0.35;
  }
  .middle {
    position: absolute;
    inset: 20%;
    display: grid;
    place-content: center;
    text-align: center;
    pointer-events: none;
  }
  .middle strong {
    font-size: 1.7rem;
    font-weight: 600;
    line-height: 1.1;
  }
  .middle small {
    overflow-wrap: anywhere;
    line-height: 1.2;
  }
  ul {
    list-style: none;
    margin: 0;
    padding: 0;
    inline-size: 100%;
    display: grid;
    gap: 0.1rem;
    font-size: 0.92rem;
  }
  li {
    display: grid;
    grid-template-columns: auto 1fr auto 3.2rem;
    align-items: center;
    gap: 0.6rem;
    padding: 0.25rem 0.5rem;
    border-radius: var(--radius);
  }
  .pointed {
    background: var(--surface-2);
  }
  .key {
    inline-size: 0.75rem;
    block-size: 0.75rem;
    border-radius: 3px;
  }
  .name {
    overflow: hidden;
    text-overflow: ellipsis;
    white-space: nowrap;
  }
  .share {
    text-align: end;
  }
</style>
