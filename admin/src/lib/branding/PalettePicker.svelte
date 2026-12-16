<script lang="ts">
  // Ready-made palettes (004 FR-056): one click fills in the colours, gradient and glass of the
  // form below. Nothing is saved until the user saves the form.
  import { t } from '$lib/i18n/index.svelte';
  import { css_style, theme_from } from '$lib/preview/look';
  import { apply_palette, current_palette, PALETTES, type palette_form } from './palettes';

  interface props {
    form: palette_form;
    disabled?: boolean;
  }
  let { form, disabled = false }: props = $props();

  const current = $derived(current_palette((k) => form.value(k)));
</script>

<fieldset class="palettes" {disabled} data-testid="palette-picker">
  <legend>{t('branding.palette.title')}</legend>
  <p class="muted">{t('branding.palette.help')}</p>
  <div class="list">
    {#each PALETTES as p (p.id)}
      <button type="button" class="palette" aria-pressed={current === p.id} data-palette={p.id} onclick={() => apply_palette(form, p)}>
        <span class="sample" style={css_style(theme_from((k) => p.values[k]))} aria-hidden="true">
          <span class="head"></span>
          <span class="sample-card"><span class="ink"></span><span class="accent"></span></span>
        </span>
        {t(`branding.palette.${p.id}`)}
      </button>
    {/each}
  </div>
</fieldset>

<style>
  .palettes {
    border: 1px solid var(--border);
    border-radius: var(--radius);
    padding-block: 0.5rem 0.8rem;
    padding-inline: 0.8rem;
    margin-block: 0 1rem;
    background: var(--surface);
    min-inline-size: 0;
  }
  legend {
    font-weight: 600;
    padding-inline: 0.25rem;
  }
  p {
    margin-block: 0 0.6rem;
    font-size: 0.9rem;
  }
  .list {
    display: grid;
    grid-template-columns: repeat(auto-fill, minmax(8rem, 1fr));
    gap: 0.6rem;
  }
  .palette {
    display: grid;
    gap: 0.4rem;
    padding: 0.4rem;
    border: 1px solid var(--border);
    border-radius: var(--radius);
    background: var(--field);
    color: var(--text);
    font: inherit;
    font-size: 0.9rem;
    text-align: center;
    cursor: pointer;
  }
  .palette:hover:not(:disabled) {
    border-color: var(--mark);
  }
  .palette[aria-pressed='true'] {
    border-color: var(--mark);
    box-shadow: 0 0 0 1px var(--mark);
    font-weight: 600;
  }
  .palette:disabled {
    opacity: 0.55;
    cursor: not-allowed;
  }
  .sample {
    display: grid;
    grid-template-rows: 0.8rem 1fr;
    block-size: 3.6rem;
    border-radius: calc(var(--radius) / 2);
    overflow: hidden;
    background: var(--p-bg-fill);
    border: 1px solid var(--border);
  }
  .head {
    background: var(--p-primary-fill);
  }
  .sample-card {
    display: flex;
    align-items: center;
    justify-content: space-between;
    margin: 0.5rem;
    padding-inline: 0.5rem;
    border-radius: 4px;
    background: var(--p-glass);
    border: 1px solid var(--p-glass-border);
  }
  .ink {
    inline-size: 45%;
    block-size: 0.3rem;
    border-radius: 999px;
    background: var(--p-text);
  }
  .accent {
    inline-size: 0.8rem;
    block-size: 0.8rem;
    border-radius: 50%;
    background: var(--p-accent);
  }
</style>
