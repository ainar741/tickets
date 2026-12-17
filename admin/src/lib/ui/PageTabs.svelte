<script lang="ts">
  // Title and tabs of a menu entry that holds several pages (TV, Kiosk): the page itself and the
  // pages whose `parent` it is, those this role may open. The branch and the level being edited
  // (`?scope=branch`) follow from tab to tab.
  import { base } from '$app/paths';
  import { page } from '$app/state';
  import { route_of, tabs_for } from '$lib/auth/permissions';
  import { session } from '$lib/auth/session.svelte';
  import { t } from '$lib/i18n/index.svelte';
  import { has_icon } from './Icon.svelte';
  import Tabs from './Tabs.svelte';

  /** Path of the menu entry (`/displays`). */
  let { root }: { root: string } = $props();

  const title = $derived(t(route_of(root)!.label));
  const query = $derived.by(() => {
    const q = new URLSearchParams();
    if (session.selected_branch_id) q.set('branch', String(session.selected_branch_id));
    if (page.url.searchParams.get('scope') === 'branch') q.set('scope', 'branch');
    const s = q.toString();
    return s ? `?${s}` : '';
  });
  /** Icons are named after the last part of the path, as in the menu. */
  const icon_of = (path: string) => {
    const name = path.split('/').at(-1)!;
    return has_icon(name) ? name : undefined;
  };
  const tabs = $derived(tabs_for(session.user?.role, root).map((r) => ({ id: r.path, label: t(r.tab ?? r.label), icon: icon_of(r.path), href: `${base}${r.path}${query}` })));
  const current = $derived(route_of(page.url.pathname.slice(base.length))?.path);
</script>

<h1>{title}</h1>
<Tabs {tabs} value={current} label={title} />
