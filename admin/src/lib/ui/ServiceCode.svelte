<script lang="ts">
  // A service's letter on its own colour, or on the bank's primary when it has none. Any colour
  // can be chosen, so the letter is white or black, whichever is readable on it.
  import { is_color, pick_text } from '$lib/preview/look';

  interface props {
    code: string;
    color?: string | null;
    title?: string;
  }
  let { code, color = null, title }: props = $props();
  const own = $derived(is_color(color) ? color : null);
</script>

<span
  class="service-code"
  {title}
  data-testid="service-code"
  style:background={own ?? 'var(--primary)'}
  style:color={own ? pick_text(own, '#FFFFFF', '#000000') : 'var(--on-primary)'}>{code}</span
>

<style>
  .service-code {
    font-weight: 700;
    border-radius: var(--radius);
    padding-inline: 0.5rem;
    min-inline-size: 2rem;
    text-align: center;
  }
</style>
