<script lang="ts">
  // App shell (US1): menu filtered by role with the user and sign-out below it, branch
  // selector, language, server time. Agents and the sign-in page get no shell.
  import '../app.css';
  import { untrack } from 'svelte';
  import { base } from '$app/paths';
  import { page } from '$app/state';
  import { menu_groups_for, menu_path_of, view_only } from '$lib/auth/permissions';
  import { session, sign_out } from '$lib/auth/session.svelte';
  import { i18n, localized, t } from '$lib/i18n/index.svelte';
  import { branch_store } from '$lib/live/branch_store.svelte';
  import { bank_look } from '$lib/look/bank_look.svelte';
  import { server_clock } from '$lib/time/server_clock';
  import { format_time } from '$lib/time/format';
  import NotAllowed from '$lib/ui/NotAllowed.svelte';
  import BankLogo from '$lib/ui/BankLogo.svelte';
  import BranchSelector from '$lib/ui/BranchSelector.svelte';
  import Icon, { has_icon } from '$lib/ui/Icon.svelte';
  import LanguageSwitch from '$lib/ui/LanguageSwitch.svelte';
  import Toast from '$lib/ui/Toast.svelte';
  import UnsavedGuard from '$lib/ui/UnsavedGuard.svelte';

  let { data, children } = $props();
  let guard = $state<UnsavedGuard>();
  /** The menu column takes the window's height less the header, so its last line is always in view. */
  let header_height = $state(0);

  /** Default page of a menu section. */
  const START: Record<string, string> = { '/setup': '/setup/branches' };

  const menu = $derived(menu_groups_for(session.user?.role));
  const branch_query = $derived(session.selected_branch_id ? `?branch=${encodeURIComponent(session.selected_branch_id)}` : '');
  const path = $derived(page.url.pathname.slice(base.length) || '/');
  const current = $derived(menu_path_of(session.user?.role, path));
  const time_zone = $derived(session.selected_branch?.timezone ?? session.branches[0]?.timezone ?? 'UTC');

  const bank_name = $derived(localized(bank_look.name));

  // The bank's look: after sign-in, when its settings or files change, and after a lost
  // connection (changes made meanwhile were not heard). Agents: see /agent, on their own store.
  const reader = $derived(session.user && session.user.role !== 'agent' ? session.user.id : null);
  const read_look = () => {
    if (session.user) void bank_look.load(session.user, null);
  };
  $effect(() => {
    if (reader === null) return;
    untrack(read_look);
    const off = [branch_store.on('settings', read_look), branch_store.on('assets', read_look)];
    return () => off.forEach((f) => f());
  });
  let was_offline = false;
  $effect(() => {
    const status = branch_store.status;
    if (status === 'live' && was_offline) untrack(read_look);
    was_offline = status === 'offline' || (was_offline && status !== 'live');
  });

  /** `/branding/library` → `library`: icons are named after the last part of the path. */
  const icon_of = (path: string) => path.split('/').at(-1)!;

  let now = $state(server_clock.now());
  $effect(() => {
    const timer = setInterval(() => (now = server_clock.now()), 1000);
    return () => clearInterval(timer);
  });
</script>

<svelte:head><title>{t('app.title')}</title></svelte:head>

{#if data.shell}
  <div class="shell">
    <header class="top" bind:offsetHeight={header_height}>
      <div class="brand" data-testid="brand">
        <BankLogo />
        <span class="names">
          {#if bank_name}<strong><bdi>{bank_name}</bdi></strong><small class="muted">{t('app.title')}</small>{:else}<strong>{t('app.title')}</strong>{/if}
        </span>
      </div>
      <BranchSelector />
      <div class="spacer"></div>
      {#if view_only(session.user?.role)}<span class="view-only" data-testid="view-only"><Icon name="view" />{t('shell.view_only')}</span>{/if}
      <LanguageSwitch />
    </header>

    <div class="side">
      <div class="column" style:--header="{header_height}px">
        <nav class="menu" aria-label={t('nav.menu')}>
          {#each menu as group (group.id)}
            <p class="group" id="menu-{group.id}">{t(`nav.group.${group.id}`)}</p>
            <ul aria-labelledby="menu-{group.id}" data-menu-group={group.id}>
              {#each group.items as item (item.path)}
                {@const href = `${base}${START[item.path] ?? item.path}${item.branch_scoped ? branch_query : ''}`}
                {@const active = current === item.path}
                {@const icon = icon_of(item.path)}
                <li>
                  <a {href} data-route={item.path} class:active aria-current={active ? 'page' : undefined}>{#if has_icon(icon)}<Icon name={icon} />{/if}{t(item.label)}</a>
                </li>
              {/each}
            </ul>
          {/each}
        </nav>
        {#if session.user}
          <div class="account" data-testid="account">
            <span class="user" title={t('shell.signed_in_as', { name: session.user.display_name })}>
              <strong><bdi>{session.user.display_name}</bdi></strong>
              <small class="muted">{t(`role.${session.user.role}`)}</small>
            </span>
            <button type="button" class="signout" onclick={() => guard?.ask(sign_out)}><Icon name="logout" directional />{t('shell.sign_out')}</button>
          </div>
        {/if}
      </div>
    </div>

    <main>
      {#if data.allowed}
        {@render children()}
      {:else}
        <NotAllowed />
      {/if}
    </main>

    <footer class="bottom muted">
      {t('shell.server_time')} : <span class="num" data-testid="server-time">{format_time(now, time_zone, i18n.lang, true)}</span>
    </footer>
  </div>
{:else}
  {@render children()}
{/if}

<UnsavedGuard bind:this={guard} />
<Toast />

<style>
  .shell {
    display: grid;
    grid-template-columns: 15rem 1fr;
    grid-template-rows: auto 1fr auto;
    grid-template-areas: 'top top' 'side main' 'side bottom';
    min-block-size: 100vh;
  }
  .top {
    grid-area: top;
    display: flex;
    align-items: center;
    gap: 1rem;
    padding-block: 0.6rem;
    padding-inline: 1.25rem;
    background: var(--surface);
    border-block-end: 1px solid var(--border);
    box-shadow: var(--shadow);
  }
  .brand {
    display: flex;
    align-items: center;
    gap: 0.75rem;
    min-block-size: 2.5rem;
    margin-inline-end: 1rem;
  }
  .names {
    display: flex;
    flex-direction: column;
    line-height: 1.2;
  }
  .names strong {
    font-size: 1.1rem;
    font-weight: 600;
  }
  .spacer {
    flex: 1;
  }
  .view-only {
    display: inline-flex;
    align-items: center;
    gap: 0.45rem;
    padding-block: 0.2rem;
    padding-inline: 0.7rem;
    border: 1px solid var(--border);
    border-radius: 999px;
    background: var(--surface-2);
    font-weight: 600;
    white-space: nowrap;
  }
  .signout {
    display: flex;
    align-items: center;
    justify-content: center;
    gap: 0.45rem;
    border: 1px solid var(--border);
    background: var(--field);
    border-radius: var(--radius);
    padding-block: 0.3rem;
    padding-inline: 0.8rem;
    cursor: pointer;
  }
  .signout:hover {
    border-color: var(--mark);
  }
  .side {
    grid-area: side;
    background: var(--surface);
    border-inline-end: 1px solid var(--border);
  }
  .column {
    position: sticky;
    inset-block-start: 0;
    display: flex;
    flex-direction: column;
    block-size: calc(100vh - var(--header));
  }
  .menu {
    flex: 1;
    min-block-size: 0;
    overflow-y: auto;
    padding-block: 1rem;
    padding-inline: 0.7rem;
  }
  .account {
    display: grid;
    gap: 0.6rem;
    padding-block: 0.8rem;
    padding-inline: 0.7rem;
    border-block-start: 1px solid var(--border);
  }
  .user {
    display: grid;
    min-inline-size: 0;
    padding-inline: 0.8rem;
    line-height: 1.3;
  }
  .user strong {
    font-weight: 600;
    overflow-wrap: anywhere;
  }
  .group {
    margin-block: 1.1rem 0.35rem;
    padding-inline: 0.8rem;
    font-size: 0.8rem;
    font-weight: 600;
    color: var(--text-muted);
  }
  .group:first-child {
    margin-block-start: 0;
  }
  .side ul {
    list-style: none;
    margin: 0;
    padding: 0;
    display: grid;
    gap: 0.15rem;
  }
  .side a {
    position: relative;
    display: flex;
    align-items: center;
    gap: 0.7rem;
    padding-block: 0.4rem;
    padding-inline: 0.8rem;
    border: 1px solid transparent;
    border-radius: 10px;
    color: var(--text-muted);
    text-decoration: none;
    transition: background-color 120ms;
  }
  .side a:hover {
    background: var(--surface-2);
    color: var(--text);
  }
  .side a.active {
    border-color: var(--border);
    background: var(--surface-2);
    color: var(--text);
    font-weight: 600;
  }
  .side a.active :global(svg) {
    color: var(--mark);
  }
  .side a.active::before {
    content: '';
    position: absolute;
    inset-inline-start: -1px;
    inset-block: 0.5rem;
    inline-size: 3px;
    border-radius: 3px;
    background: var(--mark);
  }
  main {
    grid-area: main;
    padding: 1.5rem;
    min-inline-size: 0;
  }
  .bottom {
    grid-area: bottom;
    padding-block: 0.4rem;
    padding-inline: 1.5rem;
    font-size: 0.85rem;
  }
</style>
