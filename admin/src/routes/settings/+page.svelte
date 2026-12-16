<script lang="ts">
  // Settings (US4): the groups of settings.json, each with the settings it holds. A role sees
  // only the groups with a setting it may see (004 US4); kiosk, ticket and look are on their own pages.
  import { base } from '$app/paths';
  import type { setting_definition } from '$lib/api/types';
  import { can } from '$lib/auth/permissions';
  import { session } from '$lib/auth/session.svelte';
  import { localized, t } from '$lib/i18n/index.svelte';
  import { shown_definitions } from '$lib/settings/depends_on';
  import { load_schema } from '$lib/settings/form.svelte';
  import { groups_of, group_title, settings_sections } from '$lib/settings/groups';
  import { describe_error } from '$lib/setup/text';
  import Button from '$lib/ui/Button.svelte';

  let defs = $state<setting_definition[]>([]);
  let loaded = $state(false);
  let load_error = $state('');

  async function load() {
    try {
      defs = shown_definitions(await load_schema());
      load_error = '';
    } catch (e) {
      load_error = describe_error(e);
    }
    loaded = true;
  }
  $effect(() => {
    void load();
  });

  const sections = $derived(settings_sections(groups_of(defs, session.user?.role ?? null), session.user?.role ?? null));
  const query = $derived(session.selected_branch_id ? `?branch=${encodeURIComponent(session.selected_branch_id)}` : '');
</script>

<h1>{t('nav.settings')}</h1>
<p class="muted">{t(can(session.user?.role, 'settings.edit') ? 'settings.intro' : 'settings.intro_view')}</p>

{#if load_error}
  <p class="alert-error" role="alert">{load_error} <Button onclick={load}>{t('common.retry')}</Button></p>
{:else if !loaded}
  <p class="muted">{t('common.loading')}</p>
{:else}
  {#each sections as s (s.id)}
    <section aria-labelledby="section-{s.id}" data-section={s.id}>
      <h2 id="section-{s.id}">{t(`settings.section.${s.id}`)}</h2>
      <ul class="groups">
        {#each s.groups as g (g.id)}
          <li class="card" data-group={g.id}>
            <a href="{base}/settings/{encodeURIComponent(g.id)}{query}"><strong>{group_title(g.id)}</strong></a>
            <p class="muted">{g.definitions.map((d) => localized(d.label)).join(' · ')}</p>
          </li>
        {/each}
      </ul>
    </section>
  {/each}
{/if}

<style>
  section {
    margin-block-end: 1.5rem;
  }
  .groups {
    list-style: none;
    margin: 0;
    padding: 0;
    display: grid;
    grid-template-columns: repeat(auto-fill, minmax(18rem, 1fr));
    gap: 0.75rem;
  }
  .groups li {
    margin: 0;
  }
  .groups p {
    margin-block: 0.3rem 0;
    font-size: 0.9rem;
  }
</style>
