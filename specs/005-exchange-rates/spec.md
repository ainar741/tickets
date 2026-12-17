# Feature Specification: Exchange rates in the TV ticker

**Branch**: `rania018/exchange-rates` | **Created**: 2026-12-17 | **Status**: Contract to be agreed with the API side

**Input**: "A bank shows currency exchange prices, with a small image for each currency, in the ticker text."

## Decisions

- Each currency shows two prices: the bank buys at, the bank sells at.
- Images: the app has flags for common currencies. The bank can upload its own image, to replace a
  flag or for another currency. With neither, the code stands alone.
- A bank admin types the rates (the system is offline). They are bank-wide; a branch can override them.
- The rates share the ticker band with the bank's text. (Assumed; the question was left open.)

## User Story 1 - Customers read the rates on the TV (P1)

The band at the bottom of the TV scrolls the bank's text, then every currency with its image, its
code and the two prices.

**Independent Test**: Save two rates through the API, one with an uploaded image; the TV shows both
without a restart, and still shows them, images included, when the server stops.

1. **Given** rates are on and the list has currencies, **Then** they scroll after the text, in the
   admin's order, each price behind an icon (into the bank's
   tray = it buys, out of it = it sells) instead of words in every language.
2. **Given** rates are on and there is no text, **Then** the band shows the rates alone.
3. **Given** rates are off or the list is empty, **Then** the band is as before (hidden without text).
4. **Given** the admin saves a new price, **Then** the TV shows it within seconds.

## User Story 2 - The admin keeps the rates up to date (P1)

**Independent Test**: In the settings, turn the rates on, add EUR and a currency with an uploaded
image, reorder them and save; the preview and the TV follow.

1. **Given** the rates form, **When** the admin adds, removes or moves a currency, **Then** the list is
   saved in that order.
2. **Given** a missing price, a wrong code or a currency listed twice, **Then** the form says so on the
   field and nothing is saved.
3. **Given** an image is used by a rate, **When** the admin deletes it, **Then** it is refused and the
   rates are named as the reason.

## Requirements

- **FR-001**: `exchange.show_rates` (off by default) and `exchange.rates`, at bank and branch level.
- **FR-002**: At most 20 rates, each currency once; prices above 0, for 1 or 100 units.
- **FR-003**: Prices show 2 to 4 decimals.
- **FR-004**: Uploaded images play from the TV's sha256-checked cache (constitution II).
- **FR-005**: The client profile carries the rates and their images.

**Out of scope**: automatic rate updates, rates on the kiosk, a history of rates (the audit log has it).
