import { readFileSync } from 'node:fs';
import { resolve } from 'node:path';
import { describe, expect, it } from 'vitest';
import type { setting_definition } from '../../src/lib/api/types';
import { groups_of } from '../../src/lib/settings/groups';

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
