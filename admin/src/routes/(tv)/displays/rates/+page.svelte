<script lang="ts">
  // What every TV shows: the exchange rates in the TVs' ticker,
  // for the bank or the branch, with a preview. One TV's own values are on the Screens tab.
  import { t } from '$lib/i18n/index.svelte';
  import PreviewedSettings from '$lib/preview/PreviewedSettings.svelte';
  import TvPreview from '$lib/preview/TvPreview.svelte';
</script>

<PreviewedSettings path="/displays/rates" groups={['exchange']} intro={t('displays.rates_intro')}>
  {#snippet previews(data)}
    <TvPreview {data} />
  {/snippet}
</PreviewedSettings>
