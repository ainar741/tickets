<script lang="ts">
  // Exchange rates (005): one row per currency in the TV's order, with the two prices and an
  // image (an uploaded icon, or the flag the apps have for it).
  import { base } from '$app/paths';
  import { t } from '$lib/i18n/index.svelte';
  import { move } from '$lib/setup/reorder';
  import AssetPicker from '$lib/ui/AssetPicker.svelte';
  import { FLAGS, MAX_RATES, rate_image, rates_of, UNITS, type exchange_rate } from '../exchange';
  import type { setting_field_props } from './types';

  let { def, value, set, readonly, id, error_text, assets }: setting_field_props = $props();

  const list = $derived(rates_of(value));
  const update = (i: number, change: Partial<exchange_rate>) => set(list.map((r, j) => (j === i ? { ...r, ...change } : r)));
  const number = (s: string) => (s === '' ? '' : Number(s));
</script>

<div class="rates" {id} role="group" aria-labelledby="{id}-label" data-name={def.key}>
  {#if list.length === 0}<p class="muted">{t('settings.rates.none')}</p>{/if}
  <datalist id="{id}-codes">{#each FLAGS as code (code)}<option value={code}></option>{/each}</datalist>
  {#each list as r, i (i)}
    {@const at = `${def.key}.${i}`}
    {@const name = r.currency || String(i + 1)}
    {@const image = rate_image(r, assets)}
    {@const errors = (['currency', 'unit', 'buy', 'sell', 'image'] as const).map((k) => ({ k, text: error_text(`${at}.${k}`) })).filter((e) => e.text)}
    {@const bad = (k: string) => (errors.some((e) => e.k === k) ? 'true' : undefined)}
    <fieldset class="rate" disabled={readonly} data-testid="rate">
      <legend class="visually-hidden">{name}</legend>
      <span class="image">{#if image}<img src={image} alt="" data-testid="rate-image" />{/if}</span>
      <label><span>{t('settings.rates.currency')}</span>
        <input class="code" dir="ltr" name="{at}.currency" list="{id}-codes" maxlength="3" autocomplete="off" aria-invalid={bad('currency')} value={r.currency} oninput={(e) => update(i, { currency: e.currentTarget.value.trim().toUpperCase() })} />
      </label>
      <label><span>{t('settings.rates.unit')}</span>
        <select name="{at}.unit" value={String(r.unit)} aria-invalid={bad('unit')} onchange={(e) => update(i, { unit: Number(e.currentTarget.value) })}>
          {#each UNITS as u (u)}<option value={String(u)}>{u}</option>{/each}
        </select>
      </label>
      {#each ['buy', 'sell'] as const as side (side)}
        <label><span>{t(`settings.rates.${side}`)}</span>
          <input class="price" type="number" dir="ltr" step="any" min="0" inputmode="decimal" name="{at}.{side}" aria-invalid={bad(side)} value={r[side]} oninput={(e) => update(i, { [side]: number(e.currentTarget.value) })} />
        </label>
      {/each}
      <div class="picker">
        <label for="{id}-{i}-image">{t('settings.rates.image')}</label>
        <AssetPicker id="{id}-{i}-image" name="{at}.image" {assets} kinds={def.asset_kinds ?? ['icon']} none_label={t('settings.rates.built_in')} disabled={readonly} aria-invalid={bad('image')} value={r.image} onchange={(v) => update(i, { image: v })} />
      </div>
      {#if !readonly}
        <span class="actions">
          <button type="button" class="mv" data-testid="rate-up" disabled={i === 0} aria-label={t('common.move_up', { name })} onclick={() => set(move(list, i, i - 1))}>↑</button>
          <button type="button" class="mv" data-testid="rate-down" disabled={i === list.length - 1} aria-label={t('common.move_down', { name })} onclick={() => set(move(list, i, i + 1))}>↓</button>
          <button type="button" class="link" data-testid="rate-remove" aria-label={t('settings.rates.remove_name', { name })} onclick={() => set(list.filter((_, j) => j !== i))}>{t('settings.rates.remove')}</button>
        </span>
      {/if}
      {#each errors as e (e.k)}<small class="error" role="alert">{t(`settings.rates.${e.k}`)} : {e.text}</small>{/each}
    </fieldset>
  {/each}
  {#if !readonly}
    {#if list.length < MAX_RATES}
      <button type="button" class="link" data-testid="rate-add" onclick={() => set([...list, { currency: '', unit: 1, buy: '', sell: '', image: null } satisfies exchange_rate])}>+ {t('settings.rates.add')}</button>
    {/if}
    <small class="muted">{t('settings.rates.upload')} <a href="{base}/branding/library">{t('nav.library')}</a></small>
  {/if}
</div>

<style>
  .rates {
    display: flex;
    flex-direction: column;
    gap: 0.6rem;
  }
  .rate {
    display: flex;
    flex-wrap: wrap;
    align-items: end;
    gap: 0.6rem 0.75rem;
    min-inline-size: 0;
    margin: 0;
    padding: 0.6rem 0.75rem;
    border: 1px solid var(--border);
    border-radius: var(--radius);
  }
  label {
    display: flex;
    flex-direction: column;
    gap: 0.2rem;
    font-size: 0.85rem;
  }
  .picker {
    display: flex;
    flex-direction: column;
    gap: 0.2rem;
  }
  .image {
    inline-size: 2.7rem;
    block-size: 2.2rem;
    display: grid;
    place-items: center;
  }
  .image img {
    max-inline-size: 100%;
    max-block-size: 100%;
    object-fit: contain;
  }
  .code {
    inline-size: 5rem;
    text-transform: uppercase;
  }
  .price {
    inline-size: 7rem;
  }
  .actions {
    display: flex;
    align-items: center;
    gap: 0.3rem;
    margin-inline-start: auto;
  }
  .error {
    flex-basis: 100%;
    color: var(--danger);
  }
  .link {
    border: 0;
    background: none;
    color: var(--link);
    cursor: pointer;
    align-self: flex-start;
  }
  .actions .link {
    align-self: center;
  }
  .mv {
    inline-size: 1.8rem;
    block-size: 1.8rem;
    border: 1px solid var(--border);
    border-radius: var(--radius);
    background: var(--surface);
    color: var(--text);
    cursor: pointer;
  }
  .mv:disabled {
    opacity: 0.4;
    cursor: default;
  }
</style>
