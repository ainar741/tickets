<script lang="ts">
  // Tabs as links (sections with their own URL) or as buttons bound to `value`.
  import Icon, { type icon_name } from './Icon.svelte';

  interface tab {
    id: string;
    label: string;
    icon?: icon_name;
    href?: string;
  }
  interface props {
    tabs: tab[];
    value?: string;
    label: string;
    onchange?: (id: string) => void;
  }
  let { tabs, value = $bindable(), label, onchange }: props = $props();
</script>

<nav class="tabs" aria-label={label}>
  {#each tabs as tab (tab.id)}
    {#if tab.href}
      <a href={tab.href} class:active={value === tab.id} aria-current={value === tab.id ? 'page' : undefined}>{#if tab.icon}<Icon name={tab.icon} size="1.3em" />{/if}{tab.label}</a>
    {:else}
      <button
        type="button"
        class:active={value === tab.id}
        aria-pressed={value === tab.id}
        onclick={() => {
          value = tab.id;
          onchange?.(tab.id);
        }}>{#if tab.icon}<Icon name={tab.icon} size="1.3em" />{/if}{tab.label}</button
      >
    {/if}
  {/each}
</nav>

<style>
  /* Same marks as the side menu: the open page is a raised pill with its icon in the bank's accent. */
  .tabs {
    display: flex;
    flex-wrap: wrap;
    gap: 0.4rem;
    inline-size: fit-content;
    max-inline-size: 100%;
    padding: 0.4rem;
    border: 1px solid var(--border);
    border-radius: var(--radius-card);
    background: var(--surface-2);
    margin-block: 0 1.75rem;
    margin-inline: auto;
  }
  a,
  button {
    display: inline-flex;
    align-items: center;
    gap: 0.6rem;
    padding-block: 0.6rem;
    padding-inline: 1.15rem;
    border: 1px solid transparent;
    border-radius: 11px;
    background: none;
    color: var(--text-muted);
    text-decoration: none;
    white-space: nowrap;
    cursor: pointer;
    font: inherit;
    /* One weight for all, so nothing moves when the tab changes. */
    font-weight: 500;
    transition: background-color 120ms, color 120ms;
  }
  a:hover,
  button:hover {
    background: var(--highlight);
    color: var(--text);
  }
  .active,
  .active:hover {
    border-color: var(--border);
    background: var(--surface-solid);
    color: var(--text);
    box-shadow: 0 1px 4px var(--shadow-color);
  }
  .active :global(svg) {
    color: var(--mark);
  }
</style>
