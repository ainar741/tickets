#pragma once
// Defaults of the settings and texts whose audience includes "display", read from the
// contract's settings.json and strings.json (embedded at build time under :/contracts/).
#include <QVariantMap>

namespace settings_defaults {
QVariantMap for_display();
QVariantMap texts_for_display(); // key → { fr, en, ar }
}
