// Settings pages: one per `group` of settings.json, in the order the groups first appear.
import type { role, setting_definition } from '$lib/api/types';
import { visible_setting } from '$lib/auth/permissions';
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
