<script lang="ts">
  // One customer text for someone who may only read it: where it appears and the wording
  // customers get, with the level it comes from. Nothing to type in (TextRowEditor edits).
  import { t } from '$lib/i18n/index.svelte';
  import type { texts_form } from './form.svelte';
  import { shown, type text_row } from './rows';

  interface props {
    row: text_row;
    form: texts_form;
  }
  let { row, form }: props = $props();
</script>

<section class="text" data-text={row.key} aria-label={row.key}>
  <div class="head">
    <code class="key">{row.key}</code>
    {#each row.screens as s (s)}<span class="chip" data-screen={s}>{t(`texts.screen.${s}`)}</span>{/each}
  </div>
  <dl>
    {#each row.languages as lang (lang)}
      {@const now = shown(row, form.level, {}, lang)}
      <dt>{t(`lang.${lang}`)}</dt>
      <dd data-lang={lang}>
        <bdi {lang} data-testid="text-current">{now.value}</bdi>
        <span class="chip" data-testid="text-source" data-source={now.source}>{t(`settings.source.${now.source}`)}</span>
      </dd>
    {/each}
  </dl>
</section>

<style>
  .text {
    padding-block: 0.8rem;
    border-block-end: 1px solid var(--border);
  }
  .head {
    display: flex;
    flex-wrap: wrap;
    align-items: baseline;
    gap: 0.5rem;
  }
  .key {
    font-weight: 600;
  }
  dl {
    display: grid;
    grid-template-columns: 7rem 1fr;
    gap: 0.25rem 1rem;
    margin-block: 0.4rem 0;
  }
  dt {
    color: var(--text-muted);
  }
  dd {
    margin: 0;
  }
  dd .chip {
    margin-inline-start: 0.4rem;
    color: var(--text-muted);
  }
</style>
