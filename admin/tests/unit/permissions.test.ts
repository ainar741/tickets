import { readFileSync } from 'node:fs';
import { resolve } from 'node:path';
import { ABILITIES, ROLES, view_only } from '../../src/lib/auth/permissions';
import { describe, expect, it } from 'vitest';
import type { role, setting_definition } from '../../src/lib/api/types';
import { ACTIONS, can, can_edit_asset_kind, can_edit_setting, can_open, menu_for, menu_groups_for, menu_path_of, ROUTES, route_of, tabs_for, visible_setting, type action } from '../../src/lib/auth/permissions';

const roles: role[] = ['viewer', 'branch_manager', 'bank_admin', 'superadmin'];

// The "Pages" table of routes-and-roles.md: route → [viewer, branch_manager, bank_admin, superadmin].
const PAGES: Record<string, [boolean, boolean, boolean, boolean]> = {
  '/live': [true, true, true, true],
  '/setup/branches': [false, false, true, true],
  '/setup/services': [false, false, true, true],
  '/setup/priorities': [false, false, true, true],
  '/setup/counters': [false, false, true, true],
  '/setup/users': [false, false, true, true],
  '/setup/roles': [false, false, true, true],
  '/settings/missed_call': [true, true, true, true],
  '/branding': [false, false, false, true], // 004 US4: the look is the superadmin's
  '/branding/library': [false, false, true, true],
  '/texts': [true, true, true, true],
  '/kiosk': [false, false, true, true],
  '/ticket': [false, false, true, true],
  '/displays': [false, true, true, true],
  '/ads': [false, true, true, true],
  '/playlists': [false, true, true, true],
  '/displays/layout': [false, true, true, true],
  '/displays/rates': [false, true, true, true],
  '/voice': [false, true, true, true],
  '/stats': [true, true, true, true],
  '/audit': [false, true, true, true],
  '/profile': [false, false, true, true],
  '/no-branch': [true, true, true, true],
  '/agent': [false, false, false, false],
};

// The "Actions inside pages" table.
const ACTION_TABLE: Record<action, [boolean, boolean, boolean, boolean]> = {
  'live.view': [true, true, true, true],
  'ticket.cancel': [false, true, true, true],
  'queue.reset': [false, true, true, true],
  'setup.edit': [false, false, true, true],
  'user.grantAdmin': [false, false, false, true],
  'settings.view': [true, true, true, true],
  'settings.edit': [false, false, true, true],
  'texts.edit': [false, false, true, true],
  'branding.edit': [false, false, false, true],
  'assets.edit': [false, false, true, true],
  'voice.edit': [false, false, true, true],
  'displays.view': [false, true, true, true],
  'displays.edit': [false, true, true, true],
  'ads.edit': [false, true, true, true],
  'stats.view': [true, true, true, true],
  'stats.byAgent': [false, false, true, true],
  'audit.view': [false, true, true, true],
  'profile.export': [false, false, true, true],
  'profile.import': [false, false, true, true],
};

describe('pages', () => {
  for (const [path, allowed] of Object.entries(PAGES))
    it(path, () => {
      expect(roles.map((r) => can_open(r, path))).toEqual(allowed);
    });

  it('agents open only /agent', () => {
    expect(can_open('agent', '/agent')).toBe(true);
    for (const p of Object.keys(PAGES).filter((p) => p !== '/agent')) expect(can_open('agent', p), p).toBe(false);
    expect(can_open('agent', '/unknown')).toBe(false);
    expect(menu_for('agent')).toEqual([]);
  });

  it('nobody signed in opens nothing', () => {
    expect(can_open(null, '/live')).toBe(false);
  });

  it('every route of routes-and-roles.md is in the table', () => {
    const md = readFileSync(resolve(__dirname, '../../../specs/002-admin-dashboard/contracts/routes-and-roles.md'), 'utf8');
    const routes = [...md.matchAll(/^\| `(\/[a-z\-/[\]]+)`/gm)].map((m) => m[1]!).filter((r) => r !== '/login');
    expect(routes.length).toBeGreaterThan(15);
    for (const r of routes) {
      const probe = r.replace('[group]', 'missed_call').replace(/^\/setup\/ branches.*/, '/setup/branches');
      expect(Object.keys(PAGES), r).toContain(probe);
    }
  });

  it('a viewer menu has no editing section', () => {
    expect(menu_for('viewer').map((r) => r.path)).toEqual(['/live', '/stats', '/texts', '/settings']);
  });

  it('a bank admin has the file library but not the look (004 US4)', () => {
    const paths = menu_for('bank_admin').map((r) => r.path);
    expect(paths).not.toContain('/branding');
    expect(paths).toContain('/branding/library');
    expect(can_open('bank_admin', '/branding')).toBe(false);
  });

  it('groups the menu, with each page listed once (004 FR-055)', () => {
    const shape = (r: role) => Object.fromEntries(menu_groups_for(r).map((g) => [g.id, g.items.map((i) => i.path)]));
    expect(shape('superadmin')).toEqual({
      follow: ['/live', '/stats', '/audit'],
      customer: ['/displays', '/kiosk', '/texts'],
      configure: ['/setup', '/settings', '/branding', '/profile'],
    });
    expect(shape('bank_admin').configure).toEqual(['/setup', '/settings', '/branding/library', '/profile']);
    expect(shape('branch_manager')).toEqual({ follow: ['/live', '/stats', '/audit'], customer: ['/displays', '/texts'], configure: ['/settings'] });
    expect(shape('viewer')).toEqual({ follow: ['/live', '/stats'], customer: ['/texts'], configure: ['/settings'] });
    expect(menu_groups_for('agent')).toEqual([]);
  });

  it('every listed page a role can open belongs to an entry of its menu', () => {
    for (const r of roles) {
      const menu = menu_for(r).map((m) => m.path);
      for (const route of ROUTES.filter((x) => x.group && can_open(r, x.path))) expect(menu, `${r} ${route.path}`).toContain(menu_path_of(r, route.path));
    }
    expect(menu_path_of('superadmin', '/branding/library')).toBe('/branding');
    expect(menu_path_of('bank_admin', '/branding/library')).toBe('/branding/library');
    expect(menu_path_of('branch_manager', '/playlists')).toBe('/displays');
    expect(menu_path_of('bank_admin', '/ticket')).toBe('/kiosk');
  });

  it('a menu entry lists its tabs, those the role may open', () => {
    const tabs = (r: role, path: string) => tabs_for(r, path).map((x) => x.path);
    expect(tabs('bank_admin', '/displays')).toEqual(['/displays', '/displays/layout', '/ads', '/playlists', '/voice', '/displays/rates']);
    expect(tabs('branch_manager', '/displays')).toEqual(tabs('bank_admin', '/displays'));
    expect(tabs('bank_admin', '/kiosk')).toEqual(['/kiosk', '/ticket']);
    expect(tabs('viewer', '/displays')).toEqual([]);
  });

  it('the longest route owns a path', () => {
    expect(route_of('/branding/library/')?.path).toBe('/branding/library');
    expect(route_of('/branding')?.path).toBe('/branding');
    expect(route_of('/setup/users')?.path).toBe('/setup');
  });
});

describe('actions', () => {
  it('has exactly the actions of data-model.md §2', () => {
    expect(Object.keys(ACTIONS).sort()).toEqual(Object.keys(ACTION_TABLE).sort());
  });
  for (const [action, allowed] of Object.entries(ACTION_TABLE))
    it(action, () => {
      expect(roles.map((r) => can(r, action as action))).toEqual(allowed);
      expect(can('agent', action as action)).toBe(false);
    });
});

describe('field-level rights (CR-6)', () => {
  const settings = JSON.parse(readFileSync(resolve(__dirname, '../../../contracts/settings.json'), 'utf8')) as {
    settings: setting_definition[];
  };
  const defs = settings.settings;
  const def = (key: string) => defs.find((d) => d.key === key)!;

  it('the bank look is superadmin only', () => {
    for (const key of ['brand.name', 'theme.primary', 'ticket.logo']) {
      expect(can_edit_setting('superadmin', def(key)), key).toBe(true);
      expect(can_edit_setting('bank_admin', def(key)), key).toBe(false);
    }
  });

  it('other settings are bank_admin and above', () => {
    expect(can_edit_setting('bank_admin', def('ticket.header_text'))).toBe(true);
    expect(can_edit_setting('bank_admin', def('kiosk.template'))).toBe(true);
    expect(can_edit_setting('branch_manager', def('kiosk.template'))).toBe(false);
    expect(can_edit_setting('viewer', def('missed_call.grace_minutes'))).toBe(false);
  });

  it('a role sees only the settings it may edit; read-only roles see what a bank admin edits (004 US4)', () => {
    // data-model.md §4: role → [no edit_role, edit_role bank_admin, edit_role superadmin]
    const table: Record<string, [boolean, boolean, boolean]> = {
      superadmin: [true, true, true],
      bank_admin: [true, true, false],
      branch_manager: [true, true, false],
      viewer: [true, true, false],
      agent: [true, true, false],
    };
    for (const [role, expected] of Object.entries(table)) {
      const got = [{}, { edit_role: 'bank_admin' as const }, { edit_role: 'superadmin' as const }].map((d) => visible_setting(role as never, d));
      expect(got, role).toEqual(expected);
    }
    expect(visible_setting(null, {})).toBe(false);
    for (const key of ['brand.name', 'theme.primary', 'theme.gradient', 'ticket.logo']) {
      expect(visible_setting('bank_admin', def(key)), key).toBe(false);
      expect(visible_setting('superadmin', def(key)), key).toBe(true);
    }
  });

  it('asset kinds follow the settings that use them', () => {
    for (const kind of ['logo', 'logoMono', 'background', 'font', 'ticketLogo'] as const) {
      expect(can_edit_asset_kind('bank_admin', kind, defs), kind).toBe(false);
      expect(can_edit_asset_kind('superadmin', kind, defs), kind).toBe(true);
    }
    for (const kind of ['icon', 'voicePack'] as const) expect(can_edit_asset_kind('bank_admin', kind, defs), kind).toBe(true);
    expect(can_edit_asset_kind('branch_manager', 'icon', defs)).toBe(false);
  });
});

describe('view only', () => {
  it('only the viewer changes nothing', () => {
    expect((['viewer', 'agent', 'branch_manager', 'bank_admin', 'superadmin'] as const).filter(view_only)).toEqual(['viewer']);
  });
});

describe('roles explained to the admin', () => {
  const row = (id: string) => ROLES.map((r) => ABILITIES.find((a) => a.id === id)!.access(r));

  it('follows the role table', () => {
    // viewer, agent, branch_manager, bank_admin, superadmin
    expect(row('counter')).toEqual([null, 'full', null, null, null]);
    expect(row('texts')).toEqual(['view', null, 'view', 'full', 'full']);
    expect(row('settings')).toEqual(['view', null, 'view', 'full', 'full']);
    expect(row('queue')).toEqual([null, null, 'full', 'full', 'full']);
    expect(row('branding')).toEqual([null, null, null, null, 'full']);
  });
});
