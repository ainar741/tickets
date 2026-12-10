#pragma once

#include <QJsonObject>
#include <QMap>
#include <QString>

// Reads what /live gives the kiosk: texts per language, settings, and the
// localized names of services and branches.
namespace texts {

// The text key in lang, with {placeholders} filled from vars. Looked up in
// the texts of /live, then in the contract's default (catalog), first in
// lang and then in kiosk.default_language; the key itself when all fail.
QString text(const QJsonObject &live, const QString &key, const QString &lang,
             const QMap<QString, QString> &vars = {});

// A {fr, en?, ar?} object in lang, else in fallback (never another language).
QString localized(const QJsonValue &i18n, const QString &lang,
                  const QString &fallback = QStringLiteral("fr"));

// A setting of /live, or the contract's default when /live lacks it.
QJsonValue setting(const QJsonObject &live, const QString &key);

// Fills {name} placeholders.
QString fill(QString s, const QMap<QString, QString> &vars);

} // namespace texts
