<script lang="ts">
  // What the TVs of the selected branch play (US8 AS4–AS6, FR-033): the playlists, then the files
  // they are made of. Both use one copy of the data, so a file just uploaded can be added to a
  // playlist, and a file shows which playlists use it, without reading the page again.
  import AdFiles from '$lib/ads/AdFiles.svelte';
  import { api, call } from '$lib/api/client';
  import type { ad, display, playlist } from '$lib/api/types';
  import { session } from '$lib/auth/session.svelte';
  import { t } from '$lib/i18n/index.svelte';
  import Playlists from '$lib/playlists/Playlists.svelte';
  import { describe_error } from '$lib/setup/text';
  import Button from '$lib/ui/Button.svelte';

  const branch_id = $derived(session.selected_branch_id);

  let ads = $state<ad[]>([]);
  let playlists = $state<playlist[]>([]);
  let display_list = $state<display[]>([]);
  let loaded = $state(false);
  let load_error = $state('');

  const of_branch = (id: number) => ({ params: { query: { branch_id: id } } });

  async function load(id: number | null = branch_id) {
    if (!id) return;
    try {
      const q = of_branch(id);
      const [p, a, d] = await Promise.all([call(api.GET('/playlists', q)), call(api.GET('/ads', q)), call(api.GET('/displays', q))]);
      if (id !== branch_id) return;
      playlists = p.items;
      ads = a.items;
      display_list = d.items;
      load_error = '';
    } catch (e) {
      if (id !== branch_id) return;
      load_error = describe_error(e);
    }
    loaded = true;
  }
  $effect(() => {
    loaded = false;
    void load(branch_id);
  });

  async function reread_playlists() {
    const id = branch_id;
    if (!id) return;
    const r = await call(api.GET('/playlists', of_branch(id)));
    if (id === branch_id) playlists = r.items;
  }
</script>

{#if load_error}
  <p class="alert-error" role="alert">{load_error} <Button onclick={() => load()}>{t('common.retry')}</Button></p>
{:else if !loaded}
  <p class="muted">{t('common.loading')}</p>
{:else}
  <section><Playlists bind:playlists {ads} {display_list} /></section>
  <section><AdFiles bind:ads {playlists} {reread_playlists} /></section>
{/if}

<style>
  section + section {
    margin-block-start: 2.5rem;
  }
</style>
