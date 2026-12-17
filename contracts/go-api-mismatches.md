# Contract vs the Go API: what still differs

Updated 2026-12-09: `contracts/` against the Go API on `jiro-claude` (`golang/`), after
merging `rania018/snake-case`.

The contract uses the Go API's names, and the Go API serves every operation of
`openapi.yaml` (80, with `/status` and `/status/stream`). `dev/go-api-check.py` checks the
routes and what the clients rely on.

## Decided

| Topic | Decision |
|---|---|
| Naming | snake_case for every JSON key, query and path parameter, type name, and setting and text key (`server_time`, `branch_id`, `ticket_issue_request`, `missed_call.policy`). Enum values stay as written (`adsLeft`, `restartApp`, `voicePack`), and so do template placeholders (`{ticketId}`). See the naming rule in `CLAUDE.md`. |
| Ids | Positive integers (`id`, `nullable_id`). |
| Paths | At the root, no prefix. nginx sends everything outside `/admin/` to Go, which also serves the ad and asset files (Range, ETag). |
| Login | `POST /auth/login` → `{token, expires_at, user}`; Bearer token; 12 h sessions; 401 `invalid_credentials`; 429 `too_many_attempts`. |
| Errors | `{"error": {"code", "message", "details"}}`; a body that isn't JSON gives 400 `invalid_json`. |
| Mock server | Removed. The Go API is the reference implementation. |

## Still different

- **Creating a user needs a password** in Go (`user_input.password` is optional in the
  contract). A user without a password could never log in.
- **Statistics metric names:** the contract lists `avg_wait_sec` and `avg_service_sec`; Go
  also accepts the older `avgWaitSec` and `avgServiceSec`.

## Waiting for jiro

- **Theme gradient and glass keys (004, `specs/004-look-refresh`).** Six settings added
  after `theme.danger` in `settings.json`: `theme.gradient` (enum `none | linear | radial`),
  `theme.gradient_angle` (integer 0–359), `theme.background_end`, `theme.primary_end`,
  `theme.glass` (boolean) and `theme.text_on_danger` (colours). All `edit_role: superadmin`,
  scopes global and branch, sent to every client. They use existing types only, so the Go
  API needs no code change: `go generate ./internal/catalog` copies the catalog, and the
  validation (range, options, colour format) and `/live` already work with it. The
  `brand.font_latin` and `brand.font_arabic` descriptions now name the bundled IBM Plex
  default. Old apps ignore the new keys.
- **`settings.schema.json` key pattern** still allows only camelCase
  (`^[a-z][a-zA-Z]*(\.[a-z][a-zA-Z]*)+$`), so every snake_case key fails a strict check.
  It should read `^[a-z][a-z0-9_]*(\.[a-z][a-z0-9_]*)+$`.
- **Two options removed (2026-12-17).** `display.digits` (the TV always shows 0123) and
  `transfer.position` are gone from `settings.json`, and `POST /counters/{id}/transfer` no
  longer takes `position` (it answers 400): a transferred ticket always goes to the front of
  the target queue. `golang/` has the change, with the clean-up of stored values in `upgrade`
  and `catalog.Retired` for older client profiles. Another counter app that still sends
  `position` must stop.
- **New settings group `ticker`**: `display.ticker_text` and `exchange.*` moved to it. Only
  the dashboard uses groups; keys and values are unchanged.
- **Opening hours are no longer sent to the TV (2026-12-17).** `hours.weekly` and
  `hours.holidays` lost the `display` audience: the TV never used them, and the tag offered
  them as per-TV settings. `layout_overrides` with either key now answers `not_overridable`;
  `upgrade` removes the stored ones.
