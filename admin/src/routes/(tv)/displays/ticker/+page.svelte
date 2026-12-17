<script lang="ts">
  // The band at the bottom of every TV: the bank's text and its exchange rates, for the bank or
  // the branch, with a preview. One TV's own values are on the Screens tab.
  import { t } from '$lib/i18n/index.svelte';
  import PreviewedSettings from '$lib/preview/PreviewedSettings.svelte';
  import TvPreview from '$lib/preview/TvPreview.svelte';
</script>

<PreviewedSettings path="/displays/ticker" groups={['ticker']} intro={t('displays.ticker_intro')}>
  {#snippet previews(data)}
    <TvPreview {data} />
  {/snippet}
</PreviewedSettings>
