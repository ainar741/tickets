// The bank's fonts, for the previews and for the admin itself (004 US5): each font asset is
// loaded once with the FontFace API under a family name of its own (`bq-bank-<asset id>`).
import type { asset } from '$lib/api/types';

const loaded = new Map<number, Promise<string | null>>();

/** CSS family name of a font asset. */
export const bank_family = (asset_id: number): string => `bq-bank-${String(asset_id).replace(/[^A-Za-z0-9_-]/g, '_')}`;

/**
 * Load a font asset; resolves with its family name, or null when it is not a font or cannot be
 * read (the bundled font is used then).
 */
export function load_bank_font(asset: Pick<asset, 'id' | 'kind' | 'url'> | null | undefined): Promise<string | null> {
  if (!asset || asset.kind !== 'font' || typeof FontFace === 'undefined' || typeof document === 'undefined') return Promise.resolve(null);
  let p = loaded.get(asset.id);
  if (!p) {
    const family = bank_family(asset.id);
    const face = new FontFace(family, `url(${JSON.stringify(asset.url)})`);
    p = face.load().then(
      (f) => {
        document.fonts.add(f);
        return family;
      },
      () => {
        loaded.delete(asset.id); // the next one tries again
        return null;
      },
    );
    loaded.set(asset.id, p);
  }
  return p;
}

/** `font-family` value for preview text: the bank's font first when loaded, then the dashboard's. */
export function font_stack(...families: (string | null | undefined)[]): string {
  return [...families.filter((f): f is string => !!f).map((f) => `"${f}"`), 'var(--font)'].join(', ');
}
