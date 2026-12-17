<script lang="ts">
  // What every TV shows: the layout, languages, recent calls, waiting information and ticker of the TVs,
  // for the bank or the branch, with a preview. One TV's own values are on the Screens tab.
  import { t } from '$lib/i18n/index.svelte';
  import PreviewedSettings from '$lib/preview/PreviewedSettings.svelte';
  import TvPreview from '$lib/preview/TvPreview.svelte';
</script>

<PreviewedSettings path="/displays/layout" groups={['display']} intro={t('displays.layout_intro')}>
  {#snippet previews(data)}
    <TvPreview {data} />
  {/snippet}
</PreviewedSettings>
