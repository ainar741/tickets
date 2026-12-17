<script lang="ts">
  // A settings form built from definitions (research R8): one row per setting shown at this
  // level, the banner for settings someone else changed meanwhile (R9), save and cancel.
  // Without `settings.edit` the values are plain text, with no control (`SettingValue`). A setting whose `edit_role` is above the user's is not
  // shown at all (004 US4, `visible_setting`). A failed save keeps every edit.
  import type { asset, setting_definition } from '$lib/api/types';
  import { can, can_edit_setting, visible_setting } from '$lib/auth/permissions';
  import { session } from '$lib/auth/session.svelte';
  import { localized, t } from '$lib/i18n/index.svelte';
  import { say } from '$lib/setup/text';
  import Button from '$lib/ui/Button.svelte';
  import Icon from '$lib/ui/Icon.svelte';
  import { toasts } from '$lib/ui/toast.svelte';
  import { watch_unsaved } from '$lib/ui/unsaved';
  import type { settings_form } from './form.svelte';
  import { group_title, groups_of } from './groups';
  import SettingRow from './SettingRow.svelte';

  interface props {
    form: settings_form;
    /** The settings of this form (e.g. one group), in order. */
    definitions: setting_definition[];
    assets?: asset[];
    /** Name each group of settings above its rows. */
    headings?: boolean;
  }
  let { form, definitions, assets = [], headings = false }: props = $props();

  const role = $derived(session.user?.role);
  const may_edit = $derived(can(role, 'settings.edit'));
  const shown = $derived(definitions.filter((d) => visible_setting(role, d) && form.visible(d)));
  const editable = $derived(shown.some((d) => can_edit_setting(role, d)));
  const conflicts = $derived(form.conflicts.map((k) => form.by_key.get(k)).filter((d): d is setting_definition => !!d));
  const pending = $derived(Object.keys(form.edits).length);

  $effect(() => watch_unsaved({ dirty: () => form.dirty, discard: () => form.cancel() }));

  async function save(e: SubmitEvent) {
    e.preventDefault();
    const r = await form.save();
    if (r === 'saved') toasts.push('success', t('settings.saved'));
    else if (r === 'invalid' && !form.form_error) {
      // Bring the first wrong field into view.
      requestAnimationFrame(() => document.querySelector('[data-setting] [aria-invalid="true"], [data-setting].invalid')?.scrollIntoView({ block: 'center' }));
    }
  }
</script>

<form class="settings-form" novalidate onsubmit={save} data-testid="settings-form">
  {#if !may_edit}
    <p class="note" data-testid="settings-readonly"><Icon name="view" />{t('settings.read_only')}</p>
  {/if}

  {#if conflicts.length}
    <div class="conflicts" role="alert" data-testid="settings-conflict">
      <p>{t('settings.conflict.title')}</p>
      <ul>
        {#each conflicts as d (d.key)}
          <li data-conflict={d.key}>
            <strong>{localized(d.label)}</strong>
            <Button variant="ghost" data-testid="keep-mine" onclick={() => form.keep_mine(d.key)}>{t('settings.conflict.keep')}</Button>
            <Button variant="ghost" data-testid="take-theirs" onclick={() => form.take_theirs(d.key)}>{t('settings.conflict.take')}</Button>
          </li>
        {/each}
      </ul>
    </div>
  {/if}

  {#if shown.length === 0}
    <p class="muted" data-testid="settings-empty">{t('settings.none_at_level')}</p>
  {/if}

  {#snippet rows(defs: setting_definition[])}
    {#each defs as def (def.key)}
      <SettingRow {def} {form} {assets} view_only={!can_edit_setting(role, def)} readonly={form.saving} />
    {/each}
  {/snippet}
  {#if headings}
    <!-- A group with nothing to set at this level has no row, so no heading either. -->
    {#each groups_of(shown) as g (g.id)}
      <section class="group" data-group={g.id} aria-labelledby="group-{g.id}">
        <h2 id="group-{g.id}">{group_title(g.id)}</h2>
        {@render rows(g.definitions)}
      </section>
    {/each}
  {:else}
    {@render rows(shown)}
  {/if}

  {#if may_edit && editable}
    <div class="bar" class:dirty={form.dirty}>
      {#if form.form_error}<p class="alert-error" role="alert" data-testid="settings-error">{say(form.form_error)}</p>{/if}
      <span class="muted">{form.dirty ? t('settings.pending', { count: pending }) : t('settings.no_changes')}</span>
      <Button type="button" disabled={!form.dirty || form.saving} onclick={() => form.cancel()} data-testid="settings-cancel">{t('common.cancel')}</Button>
      <Button type="submit" variant="primary" disabled={!form.dirty || form.saving} data-testid="settings-save">{form.saving ? t('settings.saving') : t('common.save')}</Button>
    </div>
  {/if}
</form>

<style>
  .note {
    display: flex;
    align-items: center;
    gap: 0.5rem;
    background: var(--surface-2);
    border: 1px solid var(--border);
    border-radius: var(--radius);
    padding-block: 0.5rem;
    padding-inline: 0.75rem;
  }
  .conflicts {
    border: 1px solid var(--warning);
    background: var(--warning-bg);
    border-radius: var(--radius);
    padding-block: 0.5rem;
    padding-inline: 0.75rem;
    margin-block-end: 0.75rem;
  }
  .conflicts p {
    margin-block: 0 0.4rem;
    font-weight: 600;
  }
  .conflicts ul {
    margin: 0;
    padding: 0;
    list-style: none;
  }
  .conflicts li {
    display: flex;
    flex-wrap: wrap;
    align-items: center;
    gap: 0.5rem;
  }
  .group {
    margin-block-end: 2rem;
  }
  .group h2 {
    margin-block: 0;
  }
  .bar {
    position: sticky;
    inset-block-end: 0;
    display: flex;
    flex-wrap: wrap;
    align-items: center;
    justify-content: flex-end;
    gap: 0.6rem;
    padding: 0.6rem 0.9rem;
    background: var(--surface-solid);
    border: 1px solid var(--border);
    border-radius: var(--radius-card);
    box-shadow: var(--shadow);
    margin-block-start: 0.5rem;
  }
  .bar .alert-error {
    flex-basis: 100%;
    margin: 0;
  }
</style>
