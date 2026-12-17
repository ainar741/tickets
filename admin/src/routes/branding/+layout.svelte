<script lang="ts">
  // The bank's look (US5): the look itself (name, logos, fonts, colours, with previews) and the
  // library of files it uses. Below the superadmin only the library is open (004 US4): no tabs.
  import { base } from '$app/paths';
  import { page } from '$app/state';
  import { can_open } from '$lib/auth/permissions';
  import { session } from '$lib/auth/session.svelte';
  import { t } from '$lib/i18n/index.svelte';
  import Tabs from '$lib/ui/Tabs.svelte';

  let { children } = $props();

  const query = $derived(session.selected_branch_id ? `?branch=${encodeURIComponent(session.selected_branch_id)}` : '');
  const current = $derived(page.url.pathname.replace(/\/+$/, '').endsWith('/library') ? 'library' : 'look');
  const tabs = $derived([
    { id: 'look', label: t('branding.tab.look'), icon: 'branding' as const, href: `${base}/branding${query}` },
    { id: 'library', label: t('branding.tab.library'), icon: 'library' as const, href: `${base}/branding/library${query}` },
  ]);
</script>

{#if can_open(session.user?.role, '/branding')}
  <h1>{t('nav.branding')}</h1>
  <Tabs {tabs} value={current} label={t('nav.branding')} />
{:else}
  <h1>{t('nav.library')}</h1>
{/if}
{@render children()}
