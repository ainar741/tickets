<script lang="ts">
  // Title and tabs shared by the two pages about ads: the files, and the playlists that use them.
  import { base } from '$app/paths';
  import { session } from '$lib/auth/session.svelte';
  import { t } from '$lib/i18n/index.svelte';
  import Tabs from '$lib/ui/Tabs.svelte';

  let { value }: { value: 'files' | 'playlists' } = $props();

  const query = $derived(session.selected_branch_id ? `?branch=${encodeURIComponent(session.selected_branch_id)}` : '');
  const tabs = $derived([
    { id: 'files', label: t('ads.tab.files'), href: `${base}/ads${query}` },
    { id: 'playlists', label: t('nav.playlists'), href: `${base}/playlists${query}` },
  ]);
</script>

<h1>{t('nav.ads')}</h1>
<Tabs {tabs} {value} label={t('nav.ads')} />
