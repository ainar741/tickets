// Edits not saved yet, anywhere on the page. Each form registers itself; `UnsavedGuard` asks
// before the user leaves, and `discard` drops the edits once they agreed.

export interface unsaved_source {
  dirty: () => boolean;
  discard: () => void;
}

const sources = new Set<unsaved_source>();

/** Watch a form; returns the function that stops, so it can be the body of an `$effect`. */
export function watch_unsaved(source: unsaved_source): () => void {
  sources.add(source);
  return () => {
    sources.delete(source);
  };
}

export const has_unsaved = (): boolean => [...sources].some((s) => s.dirty());

export function discard_unsaved(): void {
  for (const s of [...sources]) if (s.dirty()) s.discard();
}
