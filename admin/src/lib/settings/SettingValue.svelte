<script lang="ts">
  // The value of a setting for someone who may only read it: text, not a locked control, so
  // nothing on the page looks like it can be changed.
  import type { asset, setting_definition } from '$lib/api/types';
  import { i18n, localized, t } from '$lib/i18n/index.svelte';
  import { locale } from '$lib/time/format';
  import { price, rate_image, rate_name, rates_of } from './exchange';
  import { COLOR, DAYS, type holiday, type weekly_hours } from './validate';

  interface props {
    def: setting_definition;
    value: unknown;
    assets: asset[];
  }
  let { def, value, assets }: props = $props();

  const LANGS = ['fr', 'en', 'ar'] as const;
  const option = (v: unknown) => localized(def.options?.find((o) => o.value === v)?.label) || String(v ?? '');
  const texts = $derived(LANGS.map((lang) => ({ lang, text: (value as Record<string, string> | null)?.[lang] ?? '' })).filter((x) => x.text));
  const list = $derived(Array.isArray(value) ? value : []);
  const hours = $derived((value && typeof value === 'object' ? value : {}) as weekly_hours);
  const file = $derived(assets.find((a) => a.id === value) ?? null);
  const formatted = (iso: string, options: Intl.DateTimeFormatOptions) =>
    new Intl.DateTimeFormat(locale(i18n.lang), { ...options, timeZone: 'UTC' }).format(new Date(`${iso}T00:00:00Z`));
  /** 2023-01-01 was a Sunday, day "0". */
  const day_name = (day: string) => formatted(`2023-01-0${Number(day) + 1}`, { weekday: 'long' });
</script>

<div class="value" data-testid="setting-value" data-name={def.key}>
  {#if def.type === 'boolean'}
    {value === true ? t('settings.yes') : t('settings.no')}
  {:else if def.type === 'enum'}
    {option(value)}
  {:else if def.type === 'enumList'}
    {#if list.length}<ol>{#each list as v (v)}<li>{option(v)}</li>{/each}</ol>{:else}<span class="muted">{t('settings.list.empty')}</span>{/if}
  {:else if def.type === 'integer' || def.type === 'number'}
    {#if typeof value === 'number'}<span class="measure">{value}{#if def.unit}{' '}{t(`settings.unit.${def.unit}`)}{/if}</span>{:else}—{/if}
  {:else if def.type === 'i18nText'}
    {#each texts as x (x.lang)}
      <p><span class="muted">{t(`lang.${x.lang}`)} : </span><bdi lang={x.lang}>{x.text}</bdi></p>
    {:else}—{/each}
  {:else if def.type === 'color'}
    {#if typeof value === 'string' && value}
      {#if COLOR.test(value)}<span class="swatch" style:background={value}></span>{/if}<span class="num">{value}</span>
    {:else}—{/if}
  {:else if def.type === 'weeklyHours'}
    <dl>
      {#each DAYS as day (day)}
        <dt>{day_name(day)}</dt>
        <dd>
          {#each hours[day] ?? [] as r, i (i)}{i ? ' · ' : ''}<span class="num">{r.from} – {r.to}</span>{:else}<span class="muted">{t('settings.hours.closed')}</span>{/each}
        </dd>
      {/each}
    </dl>
  {:else if def.type === 'holidays'}
    {#each list as holiday[] as h, i (i)}
      <p>{formatted(h.date, { dateStyle: 'long' })}{#if h.label} · <bdi>{localized(h.label)}</bdi>{/if}</p>
    {:else}<span class="muted">{t('settings.holidays.none')}</span>{/each}
  {:else if def.type === 'exchangeRates'}
    {#each rates_of(value) as r (r.currency)}
      {@const image = rate_image(r, assets)}
      <p>{#if image}<img src={image} alt="" />{/if}<span class="num">{rate_name(r)}</span> · {t('settings.rates.buy')} <span class="num">{price(r.buy)}</span> · {t('settings.rates.sell')} <span class="num">{price(r.sell)}</span></p>
    {:else}<span class="muted">{t('settings.rates.none')}</span>{/each}
  {:else if def.type === 'asset'}
    {#if file}
      {#if file.mime_type.startsWith('image/')}<img src={file.url} alt="" />{/if}<bdi>{file.name}</bdi>
    {:else}{value ? t('asset.missing') : t('asset.none')}{/if}
  {:else if typeof value === 'string' && value}
    <bdi>{value}</bdi>
  {:else}—{/if}
</div>

<style>
  p,
  ol,
  dl,
  dd {
    margin: 0;
  }
  ol {
    padding-inline-start: 1.25rem;
  }
  dl {
    display: grid;
    grid-template-columns: max-content 1fr;
    gap: 0.15rem 1.25rem;
  }
  dt {
    color: var(--text-muted);
  }
  .swatch {
    display: inline-block;
    inline-size: 1em;
    block-size: 1em;
    margin-inline-end: 0.4rem;
    vertical-align: -0.15em;
    border: 1px solid var(--border);
    border-radius: 3px;
  }
  img {
    block-size: 2.2rem;
    margin-inline-end: 0.5rem;
    vertical-align: middle;
  }
</style>
