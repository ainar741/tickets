<script lang="ts">
  // The kiosk: its screen, and the ticket it prints.
  import PageTabs from '$lib/ui/PageTabs.svelte';

  let { children } = $props();
</script>

<PageTabs root="/kiosk" />
{@render children()}
