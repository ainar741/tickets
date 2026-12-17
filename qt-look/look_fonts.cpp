#include "look_fonts.h"

#include <QFontDatabase>
#include <QGuiApplication>
#include <QStringList>

namespace look_fonts {

namespace {

// The first family of the font files, registered once per process.
QString load(const QStringList &files)
{
    QString family;
    for (const QString &f : files) {
        const int id = QFontDatabase::addApplicationFont(QStringLiteral(":/fonts/") + f);
        if (id < 0)
            continue;
        const QStringList families = QFontDatabase::applicationFontFamilies(id);
        if (family.isEmpty() && !families.isEmpty())
            family = families.first();
    }
    return family;
}

} // namespace

families_t load_defaults()
{
    static families_t loaded;
    if (!loaded.latin.isEmpty())
        return loaded;
    const QString fallback = QGuiApplication::font().family();
    const QStringList weights{QStringLiteral("Regular"), QStringLiteral("Medium"), QStringLiteral("SemiBold"),
                              QStringLiteral("Bold")};
    QStringList latin, arabic;
    for (const QString &w : weights) {
        latin << QStringLiteral("IBMPlexSans-%1.ttf").arg(w);
        arabic << QStringLiteral("IBMPlexSansArabic-%1.ttf").arg(w);
    }
    loaded.latin = load(latin);
    loaded.arabic = load(arabic);
    if (loaded.latin.isEmpty())
        loaded.latin = fallback;
    if (loaded.arabic.isEmpty())
        loaded.arabic = loaded.latin;
    return loaded;
}

} // namespace look_fonts
