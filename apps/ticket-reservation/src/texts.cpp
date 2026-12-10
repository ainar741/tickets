#include "texts.h"

#include <QJsonValue>

#include "catalog.h"

namespace texts {

QString fill(QString s, const QMap<QString, QString> &vars)
{
    for (auto it = vars.cbegin(); it != vars.cend(); ++it)
        s.replace(QLatin1Char('{') + it.key() + QLatin1Char('}'), it.value());
    return s;
}

QString localized(const QJsonValue &i18n, const QString &lang, const QString &fallback)
{
    const QJsonObject o = i18n.toObject();
    for (const QString &l : {lang, fallback}) {
        const QString v = o.value(l).toString();
        if (!v.isEmpty())
            return v;
    }
    // Never any other language: the printed ticket asks for fr/en only and
    // must not get Arabic text by accident.
    return i18n.isString() ? i18n.toString() : QString();
}

QString text(const QJsonObject &live, const QString &key, const QString &lang, const QMap<QString, QString> &vars)
{
    const QJsonObject t = live.value(QLatin1String("texts")).toObject().value(key).toObject();
    const QString fallback = setting(live, QStringLiteral("kiosk.default_language")).toString(QStringLiteral("fr"));
    QString s;
    for (const QString &l : {lang, fallback}) {
        s = t.value(l).toString();
        if (s.isEmpty())
            s = catalog::text_default(key, l);
        if (!s.isEmpty())
            break;
    }
    return fill(s.isEmpty() ? key : s, vars);
}

QJsonValue setting(const QJsonObject &live, const QString &key)
{
    const QJsonObject settings = live.value(QLatin1String("settings")).toObject();
    if (settings.contains(key))
        return settings.value(key);
    return catalog::setting_default(key);
}

} // namespace texts
