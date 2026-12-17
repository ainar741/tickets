<script lang="ts">
  // Kiosk screen preview (research R11, US7): the services screen in the layout of
  // `kiosk.template` (button grid, list, large buttons) or the welcome screen of
  // `kiosk.idle_screen`, with the bank's colours, logo, fonts and welcome text, and the branch's
  // real services with their icons and colours. The language choice shows only when the kiosk
  // offers more than one language. Follows unsaved edits.
  import { font_stack } from '$lib/branding/fonts';
  import { t } from '$lib/i18n/index.svelte';
  import { css_style, theme_from } from './look';
  import { asset_url, catalog_text, in_lang, is_lang, lang_list, type preview_data } from './model';

  type screen_t = 'services' | 'welcome';
  let { data, screen = 'services' }: { data: preview_data; screen?: screen_t } = $props();

  const TEMPLATES = ['grid', 'list', 'largeButtons'] as const;
  const IDLE = ['logo', 'background', 'services'] as const;

  const v = (k: string) => data.value(k);
  const langs = $derived(lang_list(v('kiosk.languages'), ['ar', 'fr']));
  const lang = $derived(is_lang(v('kiosk.default_language')) && langs.includes(v('kiosk.default_language') as never) ? (v('kiosk.default_language') as (typeof langs)[number]) : langs[0]!);
  const dir = $derived(lang === 'ar' ? 'rtl' : 'ltr');
  const template = $derived(TEMPLATES.find((x) => x === v('kiosk.template')) ?? 'grid');
  const idle = $derived(IDLE.find((x) => x === v('kiosk.idle_screen')) ?? 'logo');
  // A welcome screen of "services" is the services screen itself.
  const shown = $derived<screen_t>(screen === 'welcome' && idle !== 'services' ? 'welcome' : 'services');
  const logo = $derived(asset_url(data.assets, v('brand.logo')) ?? asset_url(data.assets, v('brand.logo_mono')));
  const background = $derived(asset_url(data.assets, v('brand.background')));
  const services = $derived([...data.services].filter((s) => s.active).sort((a, b) => a.sort_order - b.sort_order));
  const columns = $derived(template === 'grid' ? (services.length > 6 ? 3 : 2) : 1);
  const theme = $derived(theme_from(v));
  const show_count = $derived(v('kiosk.show_waiting_count') !== false);
  const show_wait = $derived(v('kiosk.show_estimated_wait') === true);
  const with_image = $derived(!!background && (shown === 'services' || idle === 'background'));
  const style = $derived(
    css_style(theme, [
      `--p-font:${lang === 'ar' ? font_stack(data.fonts.arabic, data.fonts.latin) : font_stack(data.fonts.latin)}`,
      `--p-cols:${columns}`,
      with_image ? `--p-bg-image:url(${JSON.stringify(background)})` : '',
    ]),
  );
</script>

{#snippet languages(cls: string)}
  {#if langs.length > 1}
    <div class={cls} data-testid="kiosk-lang-choice">
      {#each langs as l (l)}<span class:on={l === lang} lang={l} data-lang={l}>{t(`lang.${l}`)}</span>{/each}
    </div>
  {/if}
{/snippet}

<figure class="frame" aria-label={t('preview.kiosk')}>
  <div class="screen" class:glass={theme.glass} {style} {dir} lang={lang} data-testid="kiosk-preview" data-template={template} data-screen={shown} data-gradient={theme.gradient}>
    {#if shown === 'welcome'}
      <div class="welcome-screen" data-testid="kiosk-welcome" data-idle={idle}>
        {#if idle === 'logo' && logo}<img class="big-logo" src={logo} alt="" data-testid="kiosk-logo" />{/if}
        {#if idle === 'logo'}<p class="bank big">{in_lang(v('brand.name'), lang)}</p>{/if}
        <p class="welcome big">{in_lang(v('kiosk.welcome_text'), lang)}</p>
        {#if langs.length > 1}<p class="choose">{catalog_text(data.texts, 'kiosk.choose_language', lang)}</p>{/if}
        {@render languages('lang-buttons')}
      </div>
    {:else}
      <header class="bar" data-testid="kiosk-header">
        {#if logo}<img class="logo" src={logo} alt="" data-testid="kiosk-logo" />{/if}
        <span class="bank">{in_lang(v('brand.name'), lang)}</span>
      </header>
      <p class="welcome">{in_lang(v('kiosk.welcome_text'), lang)}</p>
      <p class="choose">{catalog_text(data.texts, 'kiosk.choose_service', lang)}</p>
      <div class="services {template}" data-testid="kiosk-services">
        {#each services as s (s.id)}
          {@const icon = asset_url(data.assets, s.icon)}
          <div class="svc" style:--svc={s.color ?? theme.accent} data-service={s.id}>
            <span class="edge" data-testid="service-edge"></span>
            {#if icon}<img src={icon} alt="" class="icon" />{/if}
            <span class="name">{in_lang(s.name, lang)}</span>
            {#if show_count || show_wait}
              <span class="meta">
                {#if show_count}<span>{catalog_text(data.texts, 'kiosk.people_waiting', lang, { count: 4 })}</span>{/if}
                {#if show_wait}<span>{catalog_text(data.texts, 'kiosk.estimated_wait', lang, { minutes: 12 })}</span>{/if}
              </span>
            {/if}
          </div>
        {/each}
      </div>
      {@render languages('langs')}
    {/if}
  </div>
  <figcaption class="muted">{t('preview.kiosk')}</figcaption>
</figure>

<style>
  .frame {
    margin: 0;
  }
  .screen {
    aspect-ratio: 4 / 3;
    inline-size: 100%;
    display: flex;
    flex-direction: column;
    background:
      var(--p-bg-image, none) center / cover no-repeat,
      var(--p-bg-fill);
    color: var(--p-text);
    font-family: var(--p-font);
    border-radius: 4px;
    overflow: hidden;
    box-shadow: 0 0 0 6px #2a2a2a;
    font-size: clamp(7px, 0.9vw, 11px);
  }
  .bar {
    display: flex;
    align-items: center;
    gap: 0.8em;
    padding: 0.6em 1em;
    background: var(--p-primary-fill);
    color: var(--p-on-primary);
  }
  .logo {
    block-size: 2.4em;
    max-inline-size: 8em;
    object-fit: contain;
  }
  .bank {
    font-weight: 700;
    font-size: 1.2em;
  }
  .welcome {
    margin: 0.6em 1em 0;
    font-size: 1.5em;
    font-weight: 700;
  }
  .choose {
    margin: 0.2em 1em 0.6em;
    opacity: 0.85;
  }
  .services {
    flex: 1;
    display: grid;
    grid-template-columns: repeat(var(--p-cols), 1fr);
    grid-auto-rows: 1fr;
    gap: 0.6em;
    padding: 0 1em 0.8em;
    min-block-size: 0;
    overflow: hidden;
  }
  .svc {
    display: flex;
    flex-direction: column;
    justify-content: center;
    align-items: center;
    gap: 0.25em;
    position: relative;
    border-radius: 6px;
    background: var(--p-glass);
    border: 1px solid var(--p-glass-border);
    box-shadow: 0 0 6px var(--svc);
    color: var(--p-text);
    padding: 0.4em 0.8em;
    text-align: center;
    min-block-size: 0;
  }
  /* The service's colour, on the start side (mirrored in Arabic). */
  .edge {
    position: absolute;
    inset-block: 3px;
    inset-inline-start: 1px;
    inline-size: 3px;
    border-radius: 2px;
    background: var(--svc);
  }
  .services.list {
    gap: 0.4em;
    grid-auto-rows: minmax(0, 3.2em);
  }
  .list .svc {
    flex-direction: row;
    justify-content: flex-start;
    gap: 0.8em;
    padding-inline: 0.9em;
    text-align: start;
  }
  .list .name {
    flex: 1;
  }
  .list .meta {
    flex-direction: row;
    gap: 0.8em;
  }
  .largeButtons {
    gap: 0.9em;
    padding-inline: 2em;
  }
  .largeButtons .svc {
    border-radius: 10px;
  }
  .largeButtons .name {
    font-size: 1.8em;
  }
  .largeButtons .icon {
    block-size: 3em;
    inline-size: 3em;
  }
  .icon {
    block-size: 2em;
    inline-size: 2em;
    object-fit: contain;
  }
  .name {
    font-weight: 700;
    font-size: 1.15em;
  }
  .meta {
    display: flex;
    flex-direction: column;
    align-items: center;
    font-size: 0.85em;
    opacity: 0.9;
  }
  .langs {
    display: flex;
    justify-content: center;
    gap: 1em;
    padding: 0.4em;
    background: var(--p-glass);
    border-block-start: 1px solid var(--p-glass-border);
  }
  .glass .langs {
    backdrop-filter: blur(8px);
  }
  .langs span {
    padding: 0.15em 0.8em;
    border-radius: 4px;
  }
  .langs .on {
    background: var(--p-primary-fill);
    color: var(--p-on-primary);
    font-weight: 700;
  }
  .welcome-screen {
    flex: 1;
    display: flex;
    flex-direction: column;
    align-items: center;
    justify-content: center;
    gap: 0.6em;
    text-align: center;
    padding: 1em;
  }
  .big-logo {
    max-block-size: 30%;
    max-inline-size: 60%;
    object-fit: contain;
  }
  .big {
    margin: 0;
    font-size: 2.2em;
  }
  .bank.big {
    font-size: 1.6em;
  }
  .lang-buttons {
    display: flex;
    gap: 0.8em;
  }
  .lang-buttons span {
    padding: 0.6em 1.4em;
    border-radius: 8px;
    background: var(--p-glass);
    border: 1px solid var(--p-glass-border);
    font-weight: 700;
    font-size: 1.2em;
  }
  .lang-buttons .on {
    background: var(--p-primary-fill);
    color: var(--p-on-primary);
  }
  figcaption {
    margin-block-start: 0.35rem;
    font-size: 0.85rem;
  }
</style>
