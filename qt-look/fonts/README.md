# Bundled default fonts

Used by the kiosk and the TV when the bank has uploaded no font (`brand.font_latin`,
`brand.font_arabic`). Compiled into each binary as Qt resources under `:/fonts/`, with this
licence.

| Family | Release | Files |
|---|---|---|
| IBM Plex Sans | `@ibm/plex-sans@1.3.6` (github.com/IBM/plex) | `IBMPlexSans-{Regular,Medium,SemiBold,Bold}.ttf` |
| IBM Plex Sans Arabic | `@ibm/plex-sans-arabic@1.1.0` | `IBMPlexSansArabic-{Regular,Medium,SemiBold,Bold}.ttf` |

Licence: SIL Open Font License 1.1 (`LICENSE.txt`). Debian 13 has no package for these
fonts, so they are kept here. The admin has the same fonts in WOFF2 in `admin/static/fonts/`.
