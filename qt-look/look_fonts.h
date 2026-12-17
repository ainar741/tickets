#pragma once

#include <QString>

// The bundled default fonts (IBM Plex Sans and IBM Plex Sans Arabic, OFL, in
// :/fonts/). Used when the bank has uploaded no font (look-rendering §5).
namespace look_fonts {

struct families_t {
    QString latin;
    QString arabic;
};

// Registers the fonts once and returns their family names. Never empty: if a
// file cannot be loaded, the application font's family is returned instead.
families_t load_defaults();

} // namespace look_fonts
