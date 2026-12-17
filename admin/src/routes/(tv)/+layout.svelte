<script lang="ts">
  // Everything about the TVs in one place: the screens, what they show and what they say.
  import PageTabs from '$lib/ui/PageTabs.svelte';

  let { children } = $props();
</script>

<PageTabs root="/displays" />
{@render children()}
