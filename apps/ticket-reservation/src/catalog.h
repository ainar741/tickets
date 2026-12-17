#pragma once

#include <QJsonValue>
#include <QString>
#include <QStringList>

// The contract's defaults, embedded at build time from contracts/settings.json
// and contracts/strings.json (resource prefix /contracts). They stand in for
// whatever /live lacks: before the first read, or for a key the server does
// not send.
namespace catalog {

// The default value of a setting (null for an unknown key).
QJsonValue setting_default(const QString &key);

// The default text of key in lang (empty for an unknown key or language).
QString text_default(const QString &key, const QString &lang);

// The text keys that start with prefix ("kiosk.").
QStringList text_keys(const QString &prefix);

// A language's name in that language itself, from the kiosk.languages
// options ("ar" -> "العربية", "fr" -> "Français"). The code for an unknown one.
QString language_label(const QString &code);

} // namespace catalog
