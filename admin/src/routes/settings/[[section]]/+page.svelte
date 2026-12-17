<script lang="ts">
  // Settings (US4): one tab per section (queue and tickets, opening hours, system), each with the
  // settings of its groups in one form, at one level: the bank, the selected branch, or a service
  // in it (`?scope=branch`, `?scope=service&service=<id>`). Everything comes from the definitions:
  // a new setting in settings.json shows here with no change to this page (FR-017). Groups the
  // role edits on their own page (TV, kiosk, ticket, look) are not here a second time.
  import { goto } from '$app/navigation';
  import { base } from '$app/paths';
  import { page } from '$app/state';
  import { api, call } from '$lib/api/client';
  import type { asset, service } from '$lib/api/types';
  import { can } from '$lib/auth/permissions';
  import { id_of, session } from '$lib/auth/session.svelte';
  import { t } from '$lib/i18n/index.svelte';
  import { branch_store } from '$lib/live/branch_store.svelte';
  import { settings_form as form_state } from '$lib/settings/form.svelte';
  import { groups_of, settings_sections } from '$lib/settings/groups';
  import { SCOPES, type scope_t } from '$lib/settings/resolve';
  import ScopePicker from '$lib/settings/ScopePicker.svelte';
  import SettingsForm from '$lib/settings/SettingsForm.svelte';
  import { say } from '$lib/setup/text';
  import Button from '$lib/ui/Button.svelte';
  import type { icon_name } from '$lib/ui/Icon.svelte';
  import Tabs from '$lib/ui/Tabs.svelte';

  const form = new form_state();
  /** Tab icon of each section. */
  const ICON: Record<string, icon_name> = { queue: 'queue', hours: 'clock', screens: 'displays', system: 'system', other: 'other' };

  const role = $derived(session.user?.role ?? null);
  const params = $derived(page.url.searchParams);
  const scope = $derived<scope_t>((SCOPES as readonly string[]).includes(params.get('scope') ?? '') ? (params.get('scope') as scope_t) : 'global');
  const service_id = $derived(scope === 'service' ? id_of(params.get('service')) : null);
  const branch_id = $derived(session.selected_branch_id);

  const sections = $derived(settings_sections(groups_of(form.definitions, role), role));
  const section = $derived(sections.find((s) => s.id === page.params.section));
  const definitions = $derived(section?.groups.flatMap((g) => g.definitions) ?? []);
  const scopes = $derived(SCOPES.filter((s) => definitions.some((d) => d.scopes.includes(s))));
  const needs_assets = $derived(definitions.some((d) => d.type === 'asset' || d.type === 'exchangeRates'));
  const needs_services = $derived(scopes.includes('service'));

  // `/settings`, or a section this role does not have: the first tab.
  $effect(() => {
    const first = sections[0];
    if (form.loaded && !section && first) void goto(`${base}/settings/${first.id}${page.url.search}`, { replaceState: true });
  });

  // The branch and the branch level follow from tab to tab; a service's level is for one tab only.
  const tab_query = $derived.by(() => {
    const q = new URLSearchParams();
    if (branch_id) q.set('branch', String(branch_id));
    if (scope === 'branch') q.set('scope', 'branch');
    const s = q.toString();
    return s ? `?${s}` : '';
  });
  const tabs = $derived(sections.map((s) => ({ id: s.id, label: t(`settings.section.${s.id}`), icon: ICON[s.id], href: `${base}/settings/${s.id}${tab_query}` })));

  let services = $state<service[]>([]);
  let assets = $state<asset[]>([]);

  /** Target of the form; null while the level cannot be shown (no branch, no service). */
  const target = $derived.by(() => {
    if (scope === 'global') return { scope, scope_id: null, branch_id };
    if (!branch_id) return null;
    if (scope === 'branch') return { scope, scope_id: branch_id, branch_id };
    return service_id ? { scope, scope_id: service_id, branch_id } : null;
  });

  $effect(() => {
    if (target) void form.load(target);
  });

  $effect(() => {
    if (!needs_services) return;
    call(api.GET('/services'))
      .then((r) => (services = r.items))
      .catch(() => (services = []));
  });

  $effect(() => {
    if (!needs_assets) return;
    call(api.GET('/assets'))
      .then((r) => {
        assets = r.items;
        form.context = { assets: r.items };
      })
      .catch(() => (assets = []));
  });

  // Someone else changed settings of this branch or the bank (R9).
  $effect(() => branch_store.on('settings', () => void form.changed()));

  function pick(next: scope_t, service: number | null) {
    const q = new URLSearchParams(page.url.searchParams);
    if (next === 'global') q.delete('scope');
    else q.set('scope', next);
    if (next === 'service' && service !== null) q.set('service', String(service));
    else q.delete('service');
    const s = q.toString();
    void goto(`${page.url.pathname}${s ? `?${s}` : ''}`, { replaceState: true, keepFocus: true, noScroll: true });
  }

  // A service level with no service chosen yet opens the first one.
  $effect(() => {
    if (scope === 'service' && !service_id && services.length) pick('service', services.find((s) => s.active)?.id ?? services[0]?.id ?? null);
  });
</script>

<h1>{t('nav.settings')}</h1>

{#if form.load_error}
  <p class="alert-error" role="alert">{say(form.load_error)} <Button onclick={() => target && form.load(target)}>{t('common.retry')}</Button></p>
{:else if !section}
  <p class="muted">{t('common.loading')}</p>
{:else}
  <Tabs {tabs} value={section.id} label={t('nav.settings')} />
  <ScopePicker view_only={!can(role, 'settings.edit')} {scope} {service_id} {scopes} branch={session.selected_branch} {services} disabled={form.dirty || form.saving} onchange={pick} />
  {#if !scopes.includes(scope)}
    <p class="muted" data-testid="settings-empty">{t('settings.none_at_level')}</p>
  {:else if target && form.scope === target.scope && form.scope_id === target.scope_id}
    <SettingsForm {form} {definitions} {assets} headings />
  {:else}
    <p class="muted">{t('common.loading')}</p>
  {/if}
{/if}
