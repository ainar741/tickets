// The role table of contract README §6, as data (research R5). The menu, the route guard and
// every action button use it; the server enforces the same rules. Full matrix:
// specs/002-admin-dashboard/contracts/routes-and-roles.md.
import type { asset_kind, role, setting_definition } from '$lib/api/types';

export const ROLES: readonly role[] = ['viewer', 'agent', 'branch_manager', 'bank_admin', 'superadmin'];

/** viewer < agent < branch_manager < bank_admin < superadmin */
export const RANK: Record<role, number> = { viewer: 0, agent: 1, branch_manager: 2, bank_admin: 3, superadmin: 4 };

const STAFF: readonly role[] = ['viewer', 'branch_manager', 'bank_admin', 'superadmin'];
const MANAGERS: readonly role[] = ['branch_manager', 'bank_admin', 'superadmin'];
const ADMINS: readonly role[] = ['bank_admin', 'superadmin'];
const SUPER: readonly role[] = ['superadmin'];

export const ACTIONS = {
  'live.view': STAFF,
  'ticket.cancel': MANAGERS,
  'queue.reset': MANAGERS,
  'setup.edit': ADMINS,
  'user.grantAdmin': SUPER,
  'settings.view': STAFF,
  'settings.edit': ADMINS,
  'texts.edit': ADMINS,
  'branding.edit': SUPER,
  'assets.edit': ADMINS,
  'voice.edit': ADMINS,
  'displays.view': MANAGERS,
  'displays.edit': MANAGERS,
  'ads.edit': MANAGERS,
  'stats.view': STAFF,
  'stats.byAgent': ADMINS,
  'audit.view': MANAGERS,
  'profile.export': ADMINS,
  'profile.import': ADMINS,
} as const satisfies Record<string, readonly role[]>;

export type action = keyof typeof ACTIONS;

export function can(role: role | null | undefined, action: action): boolean {
  return !!role && (ACTIONS[action] as readonly role[]).includes(role);
}

/** A role that only looks: none of its actions changes anything (the shell says so). */
export function view_only(role: role | null | undefined): boolean {
  return !!role && role !== 'agent' && (Object.keys(ACTIONS) as action[]).every((a) => /\.(view|byAgent)$/.test(a) || !can(role, a));
}

/** What a role may do with one part of the system: change or use it, only see it, or nothing. */
export type access = 'full' | 'view' | null;

const full = (a: action) => (role: role): access => (can(role, a) ? 'full' : null);

/** The roles explained to the admin (/setup/roles), worked out from the rules above so the two cannot differ. */
export const ABILITIES: readonly { id: string; access: (role: role) => access }[] = [
  { id: 'counter', access: (role) => (role === 'agent' ? 'full' : null) },
  { id: 'live', access: full('live.view') },
  { id: 'queue', access: (role) => (can(role, 'ticket.cancel') && can(role, 'queue.reset') ? 'full' : null) },
  { id: 'stats', access: full('stats.view') },
  { id: 'stats_agent', access: full('stats.byAgent') },
  { id: 'audit', access: full('audit.view') },
  { id: 'displays', access: full('displays.edit') },
  { id: 'ads', access: full('ads.edit') },
  { id: 'texts', access: (role) => (can(role, 'texts.edit') ? 'full' : can_open(role, '/texts') ? 'view' : null) },
  { id: 'settings', access: (role) => (can(role, 'settings.edit') ? 'full' : can(role, 'settings.view') ? 'view' : null) },
  { id: 'voice', access: full('voice.edit') },
  { id: 'setup', access: full('setup.edit') },
  { id: 'profile', access: full('profile.import') },
  { id: 'branding', access: full('branding.edit') },
  { id: 'grant_admin', access: full('user.grantAdmin') },
];

/** Menu groups, in order: pages to look at, what customers see and hear, how the bank works. */
export const MENU_GROUPS = ['follow', 'customer', 'configure'] as const;
export type menu_group = (typeof MENU_GROUPS)[number];

/** Pages of the dashboard, in menu order. Pages without a `group` are reachable but not listed. */
export interface route_def {
  path: string;
  /** dictionary key of the menu label */
  label: string;
  /** dictionary key of its own tab, when the page has tabs and is not named like the menu entry */
  tab?: string;
  roles: readonly role[];
  group?: menu_group;
  /** shown as a tab of this page: listed on its own only for roles that can't open the parent */
  parent?: string;
  /** the page works on the selected branch (`?branch=` follows it) */
  branch_scoped: boolean;
}

export const ROUTES: readonly route_def[] = [
  { path: '/live', label: 'nav.live', roles: STAFF, group: 'follow', branch_scoped: true },
  { path: '/stats', label: 'nav.stats', roles: STAFF, group: 'follow', branch_scoped: true },
  { path: '/audit', label: 'nav.audit', roles: MANAGERS, group: 'follow', branch_scoped: true },

  // The TV and the kiosk: each is one entry of the menu, its other pages are tabs.
  { path: '/displays', label: 'nav.tv', tab: 'nav.displays', roles: MANAGERS, group: 'customer', branch_scoped: true },
  { path: '/displays/layout', label: 'nav.display_layout', roles: MANAGERS, group: 'customer', parent: '/displays', branch_scoped: true },
  { path: '/ads', label: 'nav.ads', roles: MANAGERS, group: 'customer', parent: '/displays', branch_scoped: true },
  { path: '/playlists', label: 'nav.playlists', roles: MANAGERS, group: 'customer', parent: '/displays', branch_scoped: true },
  // Managers read the announcement settings and the rates; admins change them.
  { path: '/voice', label: 'settings.group.announcement', roles: MANAGERS, group: 'customer', parent: '/displays', branch_scoped: true },
  { path: '/displays/rates', label: 'settings.group.exchange', roles: MANAGERS, group: 'customer', parent: '/displays', branch_scoped: true },
  { path: '/kiosk', label: 'nav.kiosk', tab: 'nav.kiosk_screen', roles: ADMINS, group: 'customer', branch_scoped: true },
  { path: '/ticket', label: 'nav.ticket', roles: ADMINS, group: 'customer', parent: '/kiosk', branch_scoped: true },
  { path: '/texts', label: 'nav.texts', roles: STAFF, group: 'customer', branch_scoped: true },

  { path: '/setup', label: 'nav.setup', roles: ADMINS, group: 'configure', branch_scoped: true },
  { path: '/settings', label: 'nav.settings', roles: STAFF, group: 'configure', branch_scoped: true },
  { path: '/branding', label: 'nav.branding', roles: SUPER, group: 'configure', branch_scoped: true },
  // Bank admins can't open the look, but upload service icons and voice packs here (004 US4).
  { path: '/branding/library', label: 'nav.library', roles: ADMINS, group: 'configure', parent: '/branding', branch_scoped: true },
  { path: '/profile', label: 'nav.profile', roles: ADMINS, group: 'configure', branch_scoped: false },

  { path: '/no-branch', label: 'nav.no_branch', roles: STAFF, branch_scoped: false },
  { path: '/agent', label: 'nav.agent', roles: ['agent'], branch_scoped: false },
];

export const PUBLIC_ROUTES = ['/login'] as const;

/** The page definition that owns a path (`/setup/users` → `/setup`; the longest wins), or undefined. */
export function route_of(path: string): route_def | undefined {
  const p = path.length > 1 ? path.replace(/\/+$/, '') : path;
  let best: route_def | undefined;
  for (const r of ROUTES) if ((p === r.path || p.startsWith(r.path + '/')) && (!best || r.path.length > best.path.length)) best = r;
  return best;
}

/**
 * May this role open this path? Paths the dashboard does not know are left to the router
 * (it shows "not found"), except for agents, who only have `/agent`.
 */
export function can_open(role: role | null | undefined, path: string): boolean {
  if (!role) return false;
  const r = route_of(path);
  if (!r) return role !== 'agent';
  return r.roles.includes(role);
}

export function menu_for(role: role | null | undefined): route_def[] {
  return ROUTES.filter((r) => r.group && !!role && r.roles.includes(role) && !(r.parent && can_open(role, r.parent)));
}

/** The menu by group; a group with no page for this role is left out. */
export function menu_groups_for(role: role | null | undefined): { id: menu_group; items: route_def[] }[] {
  const menu = menu_for(role);
  return MENU_GROUPS.map((id) => ({ id, items: menu.filter((r) => r.group === id) })).filter((g) => g.items.length > 0);
}

/** The menu entry a path belongs to: its own page, or the page it is a tab of. */
export function menu_path_of(role: role | null | undefined, path: string): string | undefined {
  const r = route_of(path);
  return r?.parent && can_open(role, r.parent) ? r.parent : r?.path;
}

/** The tabs of a menu entry: the page itself, then the pages it is the parent of, for this role. */
export function tabs_for(role: role | null | undefined, path: string): route_def[] {
  return ROUTES.filter((r) => (r.path === path || r.parent === path) && !!role && r.roles.includes(role));
}

export function rank_at_least(role: role, min: role): boolean {
  return RANK[role] >= RANK[min];
}

/** CR-6: may this role set or clear this setting? (`edit_role` absent = bank_admin) */
export function can_edit_setting(role: role | null | undefined, def: Pick<setting_definition, 'edit_role'>): boolean {
  return !!role && can(role, 'settings.edit') && rank_at_least(role, def.edit_role ?? 'bank_admin');
}

/**
 * Is this setting shown to this role at all (004 data-model §4, FR-040)? A role that edits
 * settings sees only what it may edit; the read-only roles see what a bank admin sees. What only
 * the superadmin may change (the bank's look) is never shown below the superadmin.
 */
export function visible_setting(role: role | null | undefined, def: Pick<setting_definition, 'edit_role'>): boolean {
  if (!role) return false;
  if (role === 'superadmin') return true;
  if (can(role, 'settings.edit')) return can_edit_setting(role, def);
  return RANK[def.edit_role ?? 'bank_admin'] <= RANK.bank_admin;
}

/**
 * CR-6: may this role upload or delete assets of this kind? The lowest `edit_role` among the
 * asset settings that accept the kind decides (bank_admin when none does, e.g. `icon`).
 */
export function can_edit_asset_kind(
  role: role | null | undefined,
  kind: asset_kind,
  definitions: readonly Pick<setting_definition, 'type' | 'asset_kinds' | 'edit_role'>[],
): boolean {
  if (!role || !can(role, 'assets.edit')) return false;
  const roles = definitions.filter((d) => d.type === 'asset' && d.asset_kinds?.includes(kind)).map((d) => d.edit_role ?? 'bank_admin');
  const needed = roles.length ? roles.reduce((a, b) => (RANK[a] <= RANK[b] ? a : b)) : 'bank_admin';
  return rank_at_least(role, needed);
}
