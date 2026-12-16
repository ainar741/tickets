# qt-look

The bank's look, shared by the kiosk (`apps/ticket-reservation`) and the TV (`tv-display`):
the QML module `BankQueue.Look`. The rules are in
[look-rendering.md](../specs/004-look-refresh/contracts/look-rendering.md). Everything comes
from the `theme.*` settings; no bank's colour, font or name is written here.

| File | What it is |
|---|---|
| `Look.js` | The rules as pure functions: the effective theme from the settings (`theme_from`), contrast, the colour of a large number, glass colours, gradient geometry |
| `Gradient_fill.qml` | A surface filled with one colour, or a linear (CSS angle) or radial gradient |
| `Glass_card.qml` | A card: translucent or solid (`theme.glass`), thin border, optional coloured edge on the start side, shadow or glow |
| `Glow.qml` | The shadow or glow itself (`MultiEffect`). `Glass_card` uses it only where shader effects run: the software renderer shows the card without it |
| `look_fonts.{h,cpp}` | `look_fonts::load_defaults()` registers the bundled fonts and returns their family names |
| `fonts/` | IBM Plex Sans and IBM Plex Sans Arabic, with their licence (OFL 1.1), compiled into each app under `:/fonts/` |

The admin has the same rules in TypeScript, in
[`look.ts`](../admin/src/lib/preview/look.ts), for its previews and its own pages. **Change
both together**: `tst_look` and `admin/tests/unit/look.test.ts` check the same values.

## Use it in an app

```cmake
add_subdirectory(<path to>/qt-look qt-look)
target_link_libraries(my_app PRIVATE bq_look bq_lookplugin)
```

```cpp
#include <QtPlugin>
#include "look_fonts.h"
Q_IMPORT_QML_PLUGIN(BankQueue_LookPlugin)
// after QGuiApplication:
const look_fonts::families_t fonts = look_fonts::load_defaults();
```

```qml
import BankQueue.Look
Glass_card { theme: win.theme; edge_color: win.theme.accent; edge_width: 4 }
```

At run time Debian needs `qml6-module-qtquick-shapes` and `qml6-module-qtquick-effects`
(`QT_PKGS` in [build-iso.sh](../build-iso.sh)).

## Tests

`tst_look` is built with each app and runs with its tests. On its own:

```bash
cmake -S qt-look -B qt-look/build && cmake --build qt-look/build -j
ctest --test-dir qt-look/build --output-on-failure
```

It checks the functions against reference values and sweeps every text/background pair of
the rules over three palettes (4.5:1, or 3:1 for large text).
