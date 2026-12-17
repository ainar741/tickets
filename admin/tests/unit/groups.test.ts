import { readFileSync } from 'node:fs';
import { resolve } from 'node:path';
import { describe, expect, it } from 'vitest';
import type { setting_definition } from '../../src/lib/api/types';
import { groups_of, settings_sections } from '../../src/lib/settings/groups';

const defs = (JSON.parse(readFileSync(resolve(__dirname, '../../../contracts/settings.json'), 'utf8')) as { settings: setting_definition[] }).settings;
const ids = (role?: Parameters<typeof groups_of>[1]) => groups_of(defs, role).map((g) => g.id);

describe('groups_of (004 US4)', () => {
  it('keeps every group without a role, in the order of settings.json', () => {
    expect(ids()).toEqual(expect.arrayContaining(['missed_call', 'brand', 'theme']));
    expect(ids()[0]).toBe(defs[0]!.group);
  });

  it('drops the brand and theme groups below the superadmin', () => {
    expect(ids('superadmin')).toEqual(expect.arrayContaining(['brand', 'theme']));
    for (const role of ['bank_admin', 'branch_manager', 'viewer'] as const) {
      expect(ids(role), role).not.toContain('brand');
      expect(ids(role), role).not.toContain('theme');
      expect(ids(role), role).toContain('missed_call');
    }
  });

  it('keeps only the visible settings of a group', () => {
    const ticket = groups_of(defs, 'bank_admin').find((g) => g.id === 'ticket');
    expect(ticket?.definitions.map((d) => d.key)).not.toContain('ticket.logo');
    expect(ticket?.definitions.map((d) => d.key)).toContain('ticket.qr_content');
  });
});

describe('settings_sections (004 FR-055)', () => {
  const listed = (role: Parameters<typeof settings_sections>[1]) => settings_sections(groups_of(defs, role), role).flatMap((s) => s.groups.map((g) => g.id));

  it('leaves out the groups the role edits on their own page', () => {
    const own = ['display', 'ticker', 'announcement', 'kiosk', 'ticket', 'brand', 'theme'];
    expect(listed('superadmin').sort()).toEqual(ids('superadmin').filter((id) => !own.includes(id)).sort());
    expect(listed('bank_admin').sort()).toEqual(ids('bank_admin').filter((id) => !own.includes(id)).sort());
    // A branch manager reads the TV's settings on the TV pages; the kiosk and ticket stay here.
    expect(listed('branch_manager')).toEqual(expect.arrayContaining(['kiosk', 'ticket']));
    for (const id of ['display', 'ticker', 'announcement']) expect(listed('branch_manager')).not.toContain(id);
  });

  it('keeps every group for a role without those pages', () => {
    expect(listed('viewer').sort()).toEqual(ids('viewer').sort());
    expect(listed('viewer')).toEqual(expect.arrayContaining(['kiosk', 'ticket', 'display', 'ticker', 'announcement']));
  });

  it('is three tabs for admins; read-only roles also get the screens they have no page for', () => {
    const tabs = (role: Parameters<typeof settings_sections>[1]) => settings_sections(groups_of(defs, role), role).map((s) => s.id);
    expect(tabs('bank_admin')).toEqual(['queue', 'hours', 'system']);
    expect(tabs('superadmin')).toEqual(['queue', 'hours', 'system']);
    expect(tabs('branch_manager')).toEqual(['queue', 'hours', 'screens', 'system']);
    expect(tabs('viewer')).toEqual(['queue', 'hours', 'screens', 'system']);
  });

  it('puts an unknown group under "other"', () => {
    expect(settings_sections([{ id: 'future' }, { id: 'ui' }], 'superadmin')).toEqual([
      { id: 'system', groups: [{ id: 'ui' }] },
      { id: 'other', groups: [{ id: 'future' }] },
    ]);
  });
});
