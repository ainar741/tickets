# Implementation Plan: Exchange rates in the TV ticker

**Spec**: [spec.md](spec.md)

A new setting type, `exchangeRates`, carries the list. Settings already have the levels, roles, audit,
live updates, offline copy on the TV and client profile this needs, so there is no new table or route.

| Part | Change |
|---|---|
| `contracts/` | Two settings in the group `exchange`, the type and shape in `models.schema.json`, `tv.buy`, `tv.sell` and `tv.estimated_time` in `strings.json` |
| `golang/` | `validate_exchange_rates`; images nested in a rate count as asset references and are remapped by a profile import |
| `tv-display/` | `tv.exchange_rates` with ready image URLs, `Ticker_rate.qml`, the ticker as a scrolling row, `flags/` (flag-icons, MIT) |
| `admin/` | `ExchangeRatesField.svelte`, checks, read-only view, asset references, TV preview |

Uploaded images are assets of the existing kind `icon`, which a bank admin may upload.

## Constitution Check

- **I Contract-First**: the contract changes here must be agreed with the API side before merging.
- **II Offline-First**: built-in flags ship with the app; uploaded images are cached and verified.
- **V Simplicity**: no new runtime package.
- **VI Client-Agnostic**: currencies, prices and images are data. Flags are neutral defaults.
