<script lang="ts">
  // Horizontal bars for a breakdown (research R15). Each bar is as long as its share
  // of the largest value; logical properties make bars grow from the inline start, so they
  // mirror in Arabic without extra code. A missing value shows a
  // dash, not an empty bar. The caller shows the full numbers as a table next to it.
  interface row {
    key: string;
    label: string;
    value: number | null;
  }
  interface props {
    rows: row[];
    label: string;
    format: (v: number) => string;
  }
  let { rows, label, format }: props = $props();

  const max = $derived(Math.max(0, ...rows.map((r) => r.value ?? 0)));
  const share = (v: number | null) => (v && max > 0 ? v / max : 0);
</script>

<ul class="bars" aria-label={label}>
  {#each rows as r (r.key)}
    <li data-bar={r.key}>
      <bdi class="name" title={r.label}>{r.label}</bdi>
      <span class="bar" aria-hidden="true">{#if share(r.value) > 0}<span class="fill" style:inline-size="{share(r.value) * 100}%"></span>{/if}</span>
      <span class="measure value">{r.value === null ? '—' : format(r.value)}</span>
    </li>
  {/each}
</ul>

<style>
  .bars {
    list-style: none;
    margin: 0;
    padding: 0;
    display: grid;
    gap: 0.5rem;
  }
  li {
    display: grid;
    grid-template-columns: minmax(8rem, 14rem) 1fr 6rem;
    align-items: center;
    gap: 0.75rem;
  }
  .name {
    overflow: hidden;
    text-overflow: ellipsis;
    white-space: nowrap;
  }
  .bar {
    block-size: 0.85rem;
    border-radius: 4px;
    background: var(--surface-2);
  }
  .fill {
    display: block;
    block-size: 100%;
    /* Square at the baseline, rounded at the end. */
    border-start-end-radius: 4px;
    border-end-end-radius: 4px;
    background: var(--series-1);
    transition: inline-size 200ms;
  }
  li:hover .fill {
    filter: brightness(1.12);
  }
  .value {
    text-align: end;
  }
</style>
