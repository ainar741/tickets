<script lang="ts">
  // TV screen preview (research R11): an approximation of the TV app with the layout of
  // `display.layout`, the bank's colours, logos, fonts and texts, and a sample call taken from
  // the branch's first service and counter. Follows unsaved edits.
  import { font_stack } from '$lib/branding/fonts';
  import { t } from '$lib/i18n/index.svelte';
  import { price, rate_image, rate_name, rates_of } from '$lib/settings/exchange';
  import { css_style, theme_from } from './look';
  import { asset_url, catalog_text, in_lang, lang_list, ad_percent, sample_call, sample_recent, type preview_data } from './model';

  let { data }: { data: preview_data } = $props();

  const v = (k: string) => data.value(k);
  const layout = $derived(String(v('display.layout') ?? 'adsLeft'));
  const langs = $derived(lang_list(v('display.languages'), ['ar', 'fr']));
  const shown = $derived(v('display.language_mode') === 'sideBySide' ? langs.slice(0, 2) : langs.slice(0, 1));
  /** One line of text only: the first Latin language shown, as the TV does for minutes. */
  const name_lang = $derived(shown.find((l) => l !== 'ar') ?? 'ar');
  const call = $derived(sample_call(data.services, data.counters));
  const logo = $derived(asset_url(data.assets, v('brand.logo_mono')) ?? asset_url(data.assets, v('brand.logo')));
  const background = $derived(asset_url(data.assets, v('brand.background')));
  const ticker = $derived(shown.map((l) => in_lang(v('display.ticker_text'), l)).filter(Boolean).join('  ·  '));
  const rates = $derived(v('exchange.show_rates') === true ? rates_of(v('exchange.rates')) : []);
  const active = $derived([...data.services].filter((s) => s.active).sort((a, b) => a.sort_order - b.sort_order));
  const ad_share = $derived(ad_percent(v('display.ad_ratio_percent')));
  const recent = $derived(sample_recent(active, v('display.recent_calls_mode'), v('display.recent_calls_count')));
  // People waiting and estimated time per service, as on the TV (CallsPanel.qml).
  const show_waiting = $derived(v('display.show_waiting_count') !== false);
  const show_estimate = $derived(v('display.show_estimated_wait') === true);
  const tiles = $derived(show_waiting || show_estimate ? active.map((s, i) => ({ code: s.code, color: s.color, waiting: (i * 3 + 4) % 9, minutes: ((i * 3 + 4) % 9) * 3 + 2 })) : []);
  const tile_rows = $derived(Math.ceil(tiles.length / 4));
  /** Height of the list in lines of text: it shrinks so that every row fits, as on the TV. */
  const lines = $derived(1.8 + recent.length * 1.45 + (tiles.length ? 1.7 + tile_rows * (show_estimate ? 3.1 : 1.9) : 0));
  const theme = $derived(theme_from(v));
  const style = $derived(
    css_style(theme, [
      `--p-latin:${font_stack(data.fonts.latin)}`,
      `--p-arabic:${font_stack(data.fonts.arabic, data.fonts.latin)}`,
      background ? `--p-bg-image:url(${JSON.stringify(background)})` : '',
    ]),
  );
  const tx = (key: string, lang: (typeof langs)[number]) => catalog_text(data.texts, key, lang);
</script>

{#snippet words(key: string)}
  {#each shown as l (l)}<span class="w" lang={l} dir={l === 'ar' ? 'rtl' : 'ltr'}>{tx(key, l)}</span>{/each}
{/snippet}

<!-- The TV's icons (Tv_icon.qml): into the bank's tray, or out of it. -->
{#snippet arrow(side: 'buy' | 'sell')}
  <svg class="side" viewBox="0 0 24 24" role="img" aria-label={t(`settings.rates.${side}`)}>
    <path d={`M3 14v7h18v-7 ${side === 'buy' ? 'M12 2.5v13M6.8 10.3l5.2 5.2 5.2-5.2' : 'M12 15.5v-13M6.8 7.7l5.2-5.2 5.2 5.2'}`} />
  </svg>
{/snippet}

<figure class="frame" aria-label={t('preview.tv')}>
  <div class="screen layout-{layout}" class:glass={theme.glass} {style} data-testid="tv-preview" data-layout={layout} data-gradient={theme.gradient} dir="ltr">
    <header class="bar">
      {#if logo}<img class="logo" src={logo} alt="" data-testid="tv-logo" />{/if}
      <span class="bank">
        {#each shown as l (l)}<span class="w" lang={l} dir={l === 'ar' ? 'rtl' : 'ltr'}>{in_lang(v('brand.name'), l)}</span>{/each}
      </span>
      {#if v('display.show_clock') !== false}<span class="clock">10:24</span>{/if}
    </header>
    <div class="body">
      {#if layout !== 'callsOnly' && (layout === 'adsFullscreen' || ad_share > 0)}
        <div class="ads" data-testid="tv-ads" style:flex-grow={ad_share} aria-hidden="true"><span>{t('preview.ad_area')}</span></div>
      {/if}
      <div class="calls" style:flex-grow={100 - ad_share}>
        <div class="now" data-testid="tv-call">
          <div class="one">
            <div class="label">{@render words('tv.now_serving')}</div>
            <div class="num">{call.number}</div>
            <div class="where">{@render words('tv.counter')} <strong>{call.counter_number}</strong></div>
          </div>
        </div>
        {#if layout !== 'adsFullscreen'}
          <div class="recent" data-testid="tv-recent">
            <div class="fit" style:--lines={lines}>
              <div class="label">{@render words('tv.recent_calls')}</div>
              {#each recent as r (r.number)}
                <div class="row" data-testid="tv-recent-row">{#if r.service}<span class="name">{in_lang(r.service.name, name_lang)}</span>{/if}<span>{r.number}</span><span><span class="arrow">→</span> {r.counter}</span></div>
              {/each}
              {#if tiles.length}
                <div class="waiting" data-testid="tv-waiting">
                  <div class="label">{#if show_waiting}{@render words('tv.waiting')}{/if}{#if show_waiting && show_estimate}{' · '}{/if}{#if show_estimate}{@render words('tv.estimated_time')}{/if}</div>
                  <div class="tiles">
                    {#each tiles as w (w.code)}
                      <div class="tile" style:border-color={w.color}>
                        <span><strong>{w.code}</strong>{#if show_waiting}<span data-testid="tv-waiting-count"> {w.waiting}</span>{/if}</span>
                        {#if show_estimate}<small data-testid="tv-estimate">~{w.minutes} {tx('tv.minutes', name_lang)}</small>{/if}
                      </div>
                    {/each}
                  </div>
                </div>
              {/if}
            </div>
          </div>
        {/if}
      </div>
    </div>
    {#if ticker || rates.length}
      <footer class="ticker" data-testid="tv-ticker">
        {#if ticker}<span>{ticker}</span>{/if}
        {#each rates as r (r.currency)}
          {@const image = rate_image(r, data.assets)}
          <span class="rate">{#if image}<img src={image} alt="" />{/if}<strong>{rate_name(r)}</strong> {@render arrow('buy')}{price(r.buy)} {@render arrow('sell')}{price(r.sell)}</span>
        {/each}
      </footer>
    {/if}
  </div>
  <figcaption class="muted">{t('preview.tv')}</figcaption>
</figure>

<style>
  .frame {
    margin: 0;
    container-type: inline-size;
  }
  .screen {
    aspect-ratio: 16 / 9;
    inline-size: 100%;
    display: flex;
    flex-direction: column;
    background:
      var(--p-bg-image, none) center / cover no-repeat,
      var(--p-bg-fill);
    color: var(--p-text);
    font-family: var(--p-latin);
    border-radius: 4px;
    overflow: hidden;
    box-shadow: 0 0 0 6px #1b1b1b;
    font-size: clamp(6px, 2.5cqi, 12px); /* follows the preview's width, so the calls always fit */
  }
  .w + .w {
    margin-inline-start: 0.6em;
    opacity: 0.85;
  }
  .w:lang(ar) {
    font-family: var(--p-arabic);
  }
  .bar {
    display: flex;
    align-items: center;
    gap: 0.8em;
    padding: 0.5em 0.9em;
    background: var(--p-glass);
    border-block-end: 1px solid var(--p-glass-border);
    color: var(--p-text);
  }
  .logo {
    block-size: 2.2em;
    max-inline-size: 7em;
    object-fit: contain;
  }
  .bank {
    flex: 1;
    font-weight: 700;
    font-size: 1.2em;
  }
  .clock {
    font-variant-numeric: tabular-nums;
    font-weight: 600;
  }
  .body {
    flex: 1;
    display: flex;
    gap: 0.6em;
    padding: 0.6em;
    min-block-size: 0;
  }
  .layout-adsRight .body {
    flex-direction: row-reverse;
  }
  .layout-adsTop .body {
    flex-direction: column;
  }
  .layout-adsFullscreen .body {
    position: relative;
    padding: 0;
  }
  .ads {
    flex: 3 1 0;
    min-inline-size: 0;
    min-block-size: 0;
    overflow: hidden;
    display: grid;
    place-items: center;
    background: var(--p-glass);
    border: 1px dashed color-mix(in srgb, var(--p-text) 45%, transparent);
    border-radius: 3px;
    opacity: 0.9;
  }
  .layout-adsFullscreen .ads {
    position: absolute;
    inset: 0;
    border: 0;
  }
  .calls {
    flex: 2 1 0;
    min-block-size: 0;
    display: flex;
    flex-direction: column;
    gap: 0.6em;
    min-inline-size: 0;
  }
  .layout-callsOnly .calls,
  .layout-adsTop .calls {
    flex-direction: row;
  }
  .layout-adsFullscreen .calls {
    position: absolute;
    inset-inline: 0;
    inset-block-end: 0;
    flex-direction: row;
  }
  .now {
    background: var(--p-primary-fill);
    color: var(--p-on-primary);
    box-shadow: 0 0.3em 1.2em var(--p-shadow);
    border-radius: 6px;
    padding: 0.6em;
    text-align: center;
    flex: 1 1 0;
    min-block-size: 0;
    min-inline-size: 0;
    container-type: size;
    display: grid;
    align-content: center;
  }
  /* Shrinks with its card: little height is left when the ads are on top. */
  .one {
    font-size: min(1em, calc(100cqb / 6.6), calc(100cqi / 10));
    white-space: nowrap;
  }
  .layout-adsFullscreen .now {
    container-type: normal;
    border-radius: 0;
  }
  .layout-adsFullscreen .one {
    font-size: inherit;
    display: flex;
    align-items: center;
    justify-content: center;
    gap: 1em;
  }
  .num {
    font-size: 3em;
    font-weight: 800;
    line-height: 1.1;
    color: var(--p-number-on-primary);
  }
  .layout-adsFullscreen .num {
    font-size: 2em;
  }
  .where {
    font-size: 1.1em;
  }
  .recent {
    background: var(--p-glass);
    border: 1px solid var(--p-glass-border);
    box-shadow: inset 0 1px 0 var(--p-glass-highlight);
    border-radius: 6px;
    padding: 0.5em 0.7em;
    flex: 1.4 1 0;
    min-block-size: 0;
    min-inline-size: 0;
    container-type: size;
  }
  .fit {
    font-size: min(1em, calc(100cqb / var(--lines)));
    line-height: 1.35;
  }
  .name {
    flex: 1;
    min-inline-size: 0;
    font-weight: 400;
    overflow: hidden;
    text-overflow: ellipsis;
    white-space: nowrap;
  }
  .waiting {
    margin-block-start: 0.4em;
  }
  .tiles {
    display: grid;
    grid-template-columns: repeat(4, minmax(0, 1fr));
    gap: 0.25em;
  }
  .tile {
    border: 1px solid var(--p-glass-border);
    border-radius: 4px;
    display: grid;
    justify-items: center;
    white-space: nowrap;
    overflow: hidden;
  }
  .tile small {
    font-size: 0.8em;
  }
  .label {
    font-size: 0.9em;
    opacity: 0.9;
    margin-block-end: 0.3em;
  }
  .row {
    display: flex;
    justify-content: space-between;
    gap: 0.6em;
    font-weight: 700;
    font-variant-numeric: tabular-nums;
  }
  .arrow {
    color: var(--p-number-on-bg);
  }
  .glass .bar,
  .glass .recent {
    backdrop-filter: blur(8px);
  }
  .ticker .rate {
    margin-inline-start: 3em;
  }
  .ticker .side {
    block-size: 0.9em;
    inline-size: 0.9em;
    margin-inline: 0.5em 0.25em;
    vertical-align: -0.1em;
    fill: none;
    stroke: currentColor;
    stroke-width: 2.6;
    stroke-linecap: round;
    stroke-linejoin: round;
  }
  .ticker img {
    block-size: 1.1em;
    margin-inline-end: 0.4em;
    vertical-align: -0.2em;
  }
  .ticker {
    background: var(--p-glass);
    border: 1px solid var(--p-glass-border);
    border-inline-start: 3px solid var(--p-accent);
    padding: 0.3em 0.9em;
    white-space: nowrap;
    overflow: hidden;
    text-overflow: ellipsis;
  }
  figcaption {
    margin-block-start: 0.35rem;
    font-size: 0.85rem;
  }
</style>
