<script lang="ts">
  // "Not allowed": a page, or a part of one, the user's role does not give access to.
  import { base } from '$app/paths';
  import { t } from '$lib/i18n/index.svelte';
</script>

<section class="card blocked" data-testid="not-allowed">
  <h1>{t('not_allowed.title')}</h1>
  <p>{t('not_allowed.body')}</p>
  <a href="{base}/">{t('not_allowed.home')}</a>
</section>

<style>
  .blocked {
    max-inline-size: 36rem;
  }
</style>
