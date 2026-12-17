#include "settingsdefaults.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include "log.h"

// key → default of the definitions in `list` of a contract file that the display receives.
static QVariantMap display_defaults(const QString &file, const QString &list)
{
    QVariantMap out;
    QFile f(QStringLiteral(":/contracts/") + file);
    if (!f.open(QIODevice::ReadOnly)) {
        qCWarning(lc_state).noquote() << file << "missing from resources";
        return out;
    }
    const QJsonArray defs = QJsonDocument::fromJson(f.readAll()).object().value(list).toArray();
    for (const QJsonValue &v : defs) {
        const QJsonObject d = v.toObject();
        if (d.value(QLatin1String("audience")).toArray().contains(QStringLiteral("display")))
            out.insert(d.value(QLatin1String("key")).toString(), d.value(QLatin1String("default")).toVariant());
    }
    return out;
}

QVariantMap settings_defaults::for_display()
{
    static const QVariantMap defaults = display_defaults(QStringLiteral("settings.json"), QStringLiteral("settings"));
    return defaults;
}

QVariantMap settings_defaults::texts_for_display()
{
    static const QVariantMap defaults = display_defaults(QStringLiteral("strings.json"), QStringLiteral("strings"));
    return defaults;
}
