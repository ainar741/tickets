<script lang="ts">
  // Asks before unsaved edits are lost: another page, tab or branch, the Back button, signing
  // out (`ask`), and, with the browser's own message, reloading or closing the window.
  // One instance, in the root layout; forms register with `watch_unsaved`.
  import { beforeNavigate, goto } from '$app/navigation';
  import { session } from '$lib/auth/session.svelte';
  import { t } from '$lib/i18n/index.svelte';
  import ConfirmDialog from './ConfirmDialog.svelte';
  import { discard_unsaved, has_unsaved } from './unsaved';

  let open = $state(false);
  let proceed: () => unknown = () => {};

  /** Do `action` now, or once the user agreed to lose their edits. */
  export function ask(action: () => unknown): void {
    if (!has_unsaved()) {
      void action();
      return;
    }
    proceed = action;
    open = true;
  }

  beforeNavigate((nav) => {
    // Signed out (session expired): the edits can't be saved any more, sign-in must show.
    if (!session.user || !has_unsaved()) return;
    if (nav.type === 'leave') {
      nav.cancel(); // the browser asks
      return;
    }
    const to = nav.to?.url;
    // A link to this very page reloads nothing.
    if (!to || (to.pathname === location.pathname && to.search === location.search && nav.type !== 'popstate')) return;
    nav.cancel();
    const { type, willUnload } = nav;
    const delta = nav.type === 'popstate' ? nav.delta : undefined;
    ask(() => {
      if (type === 'popstate' && delta) history.go(delta);
      else if (willUnload) location.href = to.href;
      else void goto(to);
    });
  });
</script>

<ConfirmDialog
  bind:open
  title={t('unsaved.title')}
  message={t('unsaved.message')}
  confirm_label={t('unsaved.leave')}
  cancel_label={t('unsaved.stay')}
  danger
  onconfirm={() => {
    discard_unsaved();
    void proceed();
  }}
/>
