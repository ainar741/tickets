#include "catalog.h"

#include <QFile>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace {

struct catalog_data {
    QHash<QString, QJsonObject> settings; // key -> its definition
    QHash<QString, QJsonObject> strings;  // key -> its default {fr, en, ar}
};

QJsonObject read_json(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        qWarning("catalog: %s is missing", qPrintable(path));
        return {};
    }
    return QJsonDocument::fromJson(f.readAll()).object();
}

const catalog_data &data()
{
    static const catalog_data d = [] {
        catalog_data c;
        for (const QJsonValue &v : read_json(QStringLiteral(":/contracts/settings.json")).value(QLatin1String("settings")).toArray())
            c.settings.insert(v.toObject().value(QLatin1String("key")).toString(), v.toObject());
        for (const QJsonValue &v : read_json(QStringLiteral(":/contracts/strings.json")).value(QLatin1String("strings")).toArray())
            c.strings.insert(v.toObject().value(QLatin1String("key")).toString(),
                             v.toObject().value(QLatin1String("default")).toObject());
        return c;
    }();
    return d;
}

} // namespace

namespace catalog {

QJsonValue setting_default(const QString &key)
{
    return data().settings.value(key).value(QLatin1String("default"));
}

QString text_default(const QString &key, const QString &lang)
{
    return data().strings.value(key).value(lang).toString();
}

QStringList text_keys(const QString &prefix)
{
    QStringList keys;
    for (auto it = data().strings.cbegin(); it != data().strings.cend(); ++it)
        if (it.key().startsWith(prefix))
            keys << it.key();
    return keys;
}

QString language_label(const QString &code)
{
    const QJsonArray options = data().settings.value(QStringLiteral("kiosk.languages")).value(QLatin1String("options")).toArray();
    for (const QJsonValue &o : options) {
        if (o.toObject().value(QLatin1String("value")).toString() == code) {
            const QString label = o.toObject().value(QLatin1String("label")).toObject().value(code).toString();
            if (!label.isEmpty())
                return label;
        }
    }
    return code;
}

} // namespace catalog
