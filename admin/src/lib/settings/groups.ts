// The groups of settings.json, in the order they first appear, and the tabs of the settings page.
import type { role, setting_definition } from '$lib/api/types';
import { can_open, visible_setting } from '$lib/auth/permissions';
import { t } from '$lib/i18n/index.svelte';

export interface settings_group<D = setting_definition> {
  id: string;
  definitions: D[];
}

/**
 * The groups of these settings, each with the settings `role` may see (`visible_setting`); a
 * group with none is left out. Without a role, every setting counts.
 */
export function groups_of<D extends Pick<setting_definition, 'group' | 'edit_role'>>(defs: readonly D[], role?: role | null): settings_group<D>[] {
  const out = new Map<string, D[]>();
  for (const d of defs) {
    if (role !== undefined && !visible_setting(role, d)) continue;
    let list = out.get(d.group);
    if (!list) out.set(d.group, (list = []));
    list.push(d);
  }
  return [...out].map(([id, definitions]) => ({ id, definitions }));
}

/** Name of a group in the UI language; a group the dashboard does not know yet shows its id. */
export function group_title(id: string): string {
  const key = `settings.group.${id}`;
  const text = t(key);
  return text === key ? id : text;
}

/** Groups that have a page of their own, with previews. */
const OWN_PAGE: Record<string, string> = {
  display: '/displays/layout',
  ticker: '/displays/ticker',
  announcement: '/voice',
  kiosk: '/kiosk',
  ticket: '/ticket',
  brand: '/branding',
  theme: '/branding',
};

/** Sections (tabs) of the settings page; `other` takes every group the dashboard does not know yet. */
const SECTIONS: readonly { id: string; groups: readonly string[] }[] = [
  { id: 'queue', groups: ['missed_call', 'numbering', 'priority', 'transfer', 'ticket'] },
  { id: 'hours', groups: ['hours', 'day_close'] },
  { id: 'screens', groups: ['display', 'ticker', 'announcement', 'kiosk'] },
  { id: 'system', groups: ['ui', 'retention'] },
];

/**
 * The settings page by section, without the groups this role edits on their own page. Roles that
 * can't open that page still read the group here.
 */
export function settings_sections<G extends { id: string }>(groups: readonly G[], role: role | null): { id: string; groups: G[] }[] {
  const listed = groups.filter((g) => !(OWN_PAGE[g.id] && can_open(role, OWN_PAGE[g.id]!)));
  const known = new Set(SECTIONS.flatMap((s) => s.groups));
  return [
    ...SECTIONS.map((s) => ({ id: s.id, groups: s.groups.flatMap((id) => listed.filter((g) => g.id === id)) })),
    { id: 'other', groups: listed.filter((g) => !known.has(g.id)) },
  ].filter((s) => s.groups.length > 0);
}
