// The admin wears the bank's look (004 FR-050, research R11): the global theme, logo, name and
// fonts as CSS variables on <html>, read after sign-in and again when /events names `settings`
// or `assets`. The last look is kept on this browser so the sign-in page has it from the first
// frame; the first time, src/app.css holds the contract's neutral theme.
import { api, call } from '$lib/api/client';
import { api_error } from '$lib/api/errors';
import type { asset, i18n_text, live, role } from '$lib/api/types';
import { load_bank_font } from '$lib/branding/fonts';
import { is_light, NEUTRAL, theme_from } from '$lib/preview/look';
import { admin_tokens, font_stacks, pick_logo } from './tokens';

export const LOOK_STORAGE_KEY = 'bq.admin.look';

type font_file = Pick<asset, 'id' | 'kind' | 'url'>;

/** What is kept on this browser: the settings the look needs and the files they point at. */
export interface saved_look {
  settings: Record<string, unknown>;
  logo_url: string | null;
  font_latin: font_file | null;
  font_arabic: font_file | null;
}

/** The part of the effective settings and the library that makes the look. */
export function look_of(settings: Readonly<Record<string, unknown>>, assets: readonly asset[]): saved_look {
  const kept = Object.fromEntries(Object.entries(settings).filter(([k]) => k.startsWith('theme.') || k === 'brand.name'));
  const find = (id: unknown) => (typeof id === 'number' ? (assets.find((a) => a.id === id) ?? null) : null);
  const font = (key: string): font_file | null => {
    const a = find(settings[key]);
    return a && a.kind === 'font' ? { id: a.id, kind: a.kind, url: a.url } : null;
  };
  const light = is_light(theme_from((k) => settings[k]).background);
  return {
    settings: kept,
    logo_url: pick_logo((k) => settings[k], (id) => find(id)?.url ?? null, light),
    font_latin: font('brand.font_latin'),
    font_arabic: font('brand.font_arabic'),
  };
}

/** What src/app.html sets before the app runs, so a page never flashes in other colours. */
function first_paint(look: saved_look): Record<string, string> {
  const tokens = admin_tokens(theme_from((k) => look.settings[k]));
  return { '--bg': tokens['--bg']!, '--bg-color': tokens['--bg-color']!, 'color-scheme': tokens['color-scheme']! };
}

class bank_look_t {
  /** Bank name as set by the bank ('' parts when not set). */
  name = $state.raw<i18n_text | null>(null);
  logo_url = $state<string | null>(null);
  /** The bank's primary colour, offered where a colour is still to be chosen. */
  primary = $state(String(NEUTRAL['theme.primary']));

  #reads = 0;
  #applied = 0;

  /** At start-up: the last look seen on this browser. */
  init(): void {
    try {
      const raw = localStorage.getItem(LOOK_STORAGE_KEY);
      const saved = raw ? (JSON.parse(raw) as Partial<saved_look> | null) : null;
      if (saved?.settings && typeof saved.settings === 'object') {
        this.#apply({ settings: saved.settings, logo_url: saved.logo_url ?? null, font_latin: saved.font_latin ?? null, font_arabic: saved.font_arabic ?? null });
      }
    } catch {
      /* unreadable: the neutral look */
    }
  }

  /** Read the look from the server. A failure keeps the current one: the look never blocks work. */
  async load(user: { role: role }, branch_id: number | null): Promise<void> {
    const read = ++this.#reads;
    try {
      const look = await this.#read(user, branch_id);
      if (!look || read !== this.#reads) return;
      this.#apply(look);
      try {
        localStorage.setItem(LOOK_STORAGE_KEY, JSON.stringify({ ...look, first_paint: first_paint(look) }));
      } catch {
        /* private mode */
      }
    } catch (e) {
      // A lost session (401) is handled by the pages' own calls.
      if (!(e instanceof api_error)) console.warn('bank look', e);
    }
  }

  async #read(user: { role: role }, branch_id: number | null): Promise<saved_look | null> {
    if (user.role === 'agent') {
      // Agents may not read the settings (403): their branch's live state has them.
      if (branch_id === null) return null;
      const l = (await call(api.GET('/live', { params: { query: { client: 'counter', branch_id } } }), { quiet: true })) as live;
      return look_of(l.settings as Record<string, unknown>, l.assets as asset[]);
    }
    const [settings, assets] = await Promise.all([
      call(api.GET('/settings', { params: { query: { scope: 'global' } } }), { quiet: true }),
      call(api.GET('/assets'), { quiet: true }),
    ]);
    return look_of(settings.effective as Record<string, unknown>, assets.items);
  }

  #apply(look: saved_look): void {
    const applied = ++this.#applied;
    const style = document.documentElement.style;
    const set = (vars: Record<string, string>) => {
      for (const [k, v] of Object.entries(vars)) style.setProperty(k, v);
    };
    const theme = theme_from((k) => look.settings[k]);
    set(admin_tokens(theme));
    this.primary = theme.primary;
    this.name = (look.settings['brand.name'] as i18n_text | null | undefined) ?? null;
    this.logo_url = look.logo_url;
    void Promise.all([load_bank_font(look.font_latin), load_bank_font(look.font_arabic)]).then(([latin, arabic]) => {
      if (applied === this.#applied) set(font_stacks(latin, arabic));
    });
  }
}

export const bank_look = new bank_look_t();
