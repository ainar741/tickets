<script lang="ts">
  // The bank's logo (004 FR-050). Nothing is drawn without one, or when its file is gone
  // (the sign-in page may remember a logo deleted since).
  import { bank_look } from '$lib/look/bank_look.svelte';

  let { size = '2.4rem' }: { size?: string } = $props();

  let failed = $state<string | null>(null);
  const url = $derived(bank_look.logo_url);
</script>

{#if url && url !== failed}
  <!-- The bank's name is written next to it when it is set. -->
  <img src={url} alt="" data-testid="bank-logo" style:--size={size} onerror={() => (failed = url)} />
{/if}

<style>
  img {
    block-size: var(--size);
    inline-size: auto;
    max-inline-size: calc(var(--size) * 4);
    object-fit: contain;
  }
</style>
