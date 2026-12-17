import { describe, expect, it, vi } from 'vitest';
import { discard_unsaved, has_unsaved, watch_unsaved } from '../../src/lib/ui/unsaved';

describe('unsaved edits', () => {
  it('follows the forms on the page and discards only the edited ones', () => {
    let edited = false;
    const discard = vi.fn(() => (edited = false));
    const clean = vi.fn();
    const stop = [watch_unsaved({ dirty: () => edited, discard }), watch_unsaved({ dirty: () => false, discard: clean })];
    expect(has_unsaved()).toBe(false);
    edited = true;
    expect(has_unsaved()).toBe(true);
    discard_unsaved();
    expect(discard).toHaveBeenCalledOnce();
    expect(clean).not.toHaveBeenCalled();
    expect(has_unsaved()).toBe(false);
    edited = true;
    stop.forEach((f) => f());
    expect(has_unsaved()).toBe(false);
  });
});
