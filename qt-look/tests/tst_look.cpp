// The look rules of specs/004-look-refresh/contracts/look-rendering.md, run from
// Look.js in a plain QJSEngine (no window), and the bundled default fonts.
#include <QFile>
#include <QFontDatabase>
#include <QJSEngine>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QRegularExpression>
#include <QTest>
#include <QtQml/qqmlextensionplugin.h>

Q_IMPORT_QML_PLUGIN(BankQueue_LookPlugin)

#include "look_fonts.h"

namespace {

struct palette_t {
    const char *name;
    QVariantMap values;
};

// The three reference palettes of quickstart.md. "Default" is the contract's
// neutral theme.
QList<palette_t> reference_palettes()
{
    const QVariantMap base{
        {QStringLiteral("theme.primary"), QStringLiteral("#0B3D91")},
        {QStringLiteral("theme.primary_end"), QStringLiteral("#0B3D91")},
        {QStringLiteral("theme.accent"), QStringLiteral("#F2A900")},
        {QStringLiteral("theme.background"), QStringLiteral("#061E48")},
        {QStringLiteral("theme.background_end"), QStringLiteral("#061E48")},
        {QStringLiteral("theme.surface"), QStringLiteral("#0E2F66")},
        {QStringLiteral("theme.text"), QStringLiteral("#FFFFFF")},
        {QStringLiteral("theme.text_on_primary"), QStringLiteral("#FFFFFF")},
        {QStringLiteral("theme.text_on_accent"), QStringLiteral("#1A1A1A")},
        {QStringLiteral("theme.text_on_danger"), QStringLiteral("#FFFFFF")},
        {QStringLiteral("theme.success"), QStringLiteral("#2E7D32")},
        {QStringLiteral("theme.warning"), QStringLiteral("#F9A825")},
        {QStringLiteral("theme.danger"), QStringLiteral("#E53935")},
        {QStringLiteral("theme.gradient"), QStringLiteral("none")},
        {QStringLiteral("theme.gradient_angle"), 135},
        {QStringLiteral("theme.glass"), true},
    };
    QVariantMap light = base;
    for (auto [k, v] : std::initializer_list<std::pair<const char *, const char *>>{
             {"theme.background", "#FFFFFF"}, {"theme.background_end", "#FFFFFF"},
             {"theme.surface", "#EDF2EA"}, {"theme.primary", "#4C8C1E"}, {"theme.primary_end", "#4C8C1E"},
             {"theme.accent", "#3E7A17"}, {"theme.text", "#404041"}, {"theme.text_on_primary", "#FFFFFF"},
             {"theme.text_on_accent", "#FFFFFF"}, {"theme.danger", "#C62828"}})
        light.insert(QLatin1String(k), QLatin1String(v));
    QVariantMap dark = base;
    for (auto [k, v] : std::initializer_list<std::pair<const char *, const char *>>{
             {"theme.gradient", "linear"}, {"theme.background", "#06210F"}, {"theme.background_end", "#0D3B1C"},
             {"theme.surface", "#123D22"}, {"theme.primary", "#3E7A17"}, {"theme.primary_end", "#2A5E10"},
             {"theme.accent", "#8BD45E"}, {"theme.text", "#F2F7EF"}, {"theme.text_on_primary", "#FFFFFF"},
             {"theme.text_on_accent", "#0B1F0F"}, {"theme.danger", "#F47C80"}, {"theme.text_on_danger", "#1A0505"}})
        dark.insert(QLatin1String(k), QLatin1String(v));
    return {{"default", base}, {"bna-light", light}, {"bna-dark", dark}};
}

} // namespace

class tst_look : public QObject
{
    Q_OBJECT

    QJSEngine m_js;

    QJSValue call(const char *fn, const QJSValueList &args)
    {
        QJSValue f = m_js.globalObject().property(QLatin1String(fn));
        if (!f.isCallable())
            qFatal("Look.js has no function %s", fn);
        QJSValue r = f.call(args);
        if (r.isError())
            qFatal("%s: %s", fn, qPrintable(r.toString()));
        return r;
    }
    double contrast(const QString &a, const QString &b) { return call("contrast", {a, b}).toNumber(); }

private slots:
    void initTestCase()
    {
        QFile f(QStringLiteral(LOOK_JS));
        QVERIFY(f.open(QIODevice::ReadOnly));
        QString src = QString::fromUtf8(f.readAll());
        src.remove(QStringLiteral(".pragma library")); // QML-only directive
        const QJSValue r = m_js.evaluate(src, QStringLiteral(LOOK_JS));
        QVERIFY2(!r.isError(), qPrintable(r.toString()));
    }

    void contrast_matches_wcag()
    {
        QCOMPARE(qRound(contrast(QStringLiteral("#FFFFFF"), QStringLiteral("#000000")) * 100), 2100);
        QCOMPARE(qRound(contrast(QStringLiteral("#777777"), QStringLiteral("#FFFFFF")) * 100), 448);
        // Order does not matter.
        QCOMPARE(contrast(QStringLiteral("#0B3D91"), QStringLiteral("#FFFFFF")),
                 contrast(QStringLiteral("#FFFFFF"), QStringLiteral("#0B3D91")));
    }

    void mixes_and_composites()
    {
        QCOMPARE(call("mix", {QStringLiteral("#000000"), QStringLiteral("#FFFFFF"), 0.5}).toString(), QStringLiteral("#808080"));
        QCOMPARE(call("with_alpha", {QStringLiteral("#112233"), 0.5}).toString(), QStringLiteral("#80112233"));
        QCOMPARE(call("with_alpha", {QStringLiteral("#112233"), 1}).toString(), QStringLiteral("#112233"));
        QCOMPARE(call("over", {QStringLiteral("#80FFFFFF"), QStringLiteral("#000000")}).toString(), QStringLiteral("#808080"));
        QVERIFY(call("is_light", {QStringLiteral("#FFFFFF")}).toBool());
        QVERIFY(!call("is_light", {QStringLiteral("#061E48")}).toBool());
    }

    void picks_a_readable_text()
    {
        // Accent on white passes 3:1: kept. Yellow on white fails: the text colour instead.
        QCOMPARE(call("pick_text", {QStringLiteral("#FFFFFF"), QStringLiteral("#3E7A17"), QStringLiteral("#404041"), 3}).toString(),
                 QStringLiteral("#3E7A17"));
        QCOMPARE(call("pick_text", {QStringLiteral("#FFFFFF"), QStringLiteral("#F2E600"), QStringLiteral("#404041"), 3}).toString(),
                 QStringLiteral("#404041"));
    }

    void gradient_points_follow_css_data()
    {
        QTest::addColumn<int>("angle");
        QTest::addColumn<QList<int>>("points"); // x1, y1, x2, y2 on a 200 x 100 box
        QTest::newRow("0 = to top") << 0 << QList<int>{100, 100, 100, 0};
        QTest::newRow("90 = to right") << 90 << QList<int>{0, 50, 200, 50};
        QTest::newRow("180 = to bottom") << 180 << QList<int>{100, 0, 100, 100};
        // 135: towards the bottom right. Line length |w sin| + |h cos| = 212.1, so the
        // ends are the centre -/+ (75, 75).
        QTest::newRow("135") << 135 << QList<int>{25, -25, 175, 125};
    }

    void gradient_points_follow_css()
    {
        QFETCH(int, angle);
        QFETCH(QList<int>, points);
        const QJSValue p = call("gradient_points", {angle, 200, 100});
        const QList<int> got{qRound(p.property("x1").toNumber()), qRound(p.property("y1").toNumber()),
                             qRound(p.property("x2").toNumber()), qRound(p.property("y2").toNumber())};
        QCOMPARE(got, points);
    }

    void glass_follows_the_background()
    {
        const QList<palette_t> p = reference_palettes();
        const QJSValue dark = call("theme_from", {m_js.toScriptValue(p[0].values)});
        const QJSValue light = call("theme_from", {m_js.toScriptValue(p[1].values)});
        // Fill: the surface at 0.62; border: the text colour, light on dark and dark on light.
        QCOMPARE(call("glass_fill", {dark}).toString(), QStringLiteral("#9E0E2F66"));
        QCOMPARE(call("glass_border", {dark}).toString(), QStringLiteral("#29FFFFFF"));
        QCOMPARE(call("glass_border", {light}).toString(), QStringLiteral("#29404041"));
        // The top highlight only on dark backgrounds.
        QCOMPARE(call("glass_highlight", {light}).toString(), QStringLiteral("transparent"));
        QVERIFY(call("glass_highlight", {dark}).toString() != QLatin1String("transparent"));
        // Glass off: a solid surface.
        QVariantMap solid = p[0].values;
        solid.insert(QStringLiteral("theme.glass"), false);
        QCOMPARE(call("glass_fill", {call("theme_from", {m_js.toScriptValue(solid)})}).toString(), QStringLiteral("#0E2F66"));
    }

    void theme_from_falls_back_on_bad_values()
    {
        QVariantMap bad{
            {QStringLiteral("theme.primary"), QStringLiteral("blue")},
            {QStringLiteral("theme.gradient"), QStringLiteral("conic")},
            {QStringLiteral("theme.gradient_angle"), 999},
            {QStringLiteral("display.accent_color"), QStringLiteral("#123456")},
        };
        const QVariantMap defaults = reference_palettes()[0].values;
        const QVariantMap aliases{{QStringLiteral("theme.accent"), QStringLiteral("display.accent_color")}};
        const QJSValue t = call("theme_from", {m_js.toScriptValue(bad), m_js.toScriptValue(defaults), m_js.toScriptValue(aliases)});
        QCOMPARE(t.property("primary").toString(), QStringLiteral("#0B3D91"));
        QCOMPARE(t.property("gradient").toString(), QStringLiteral("none"));
        QCOMPARE(t.property("gradient_angle").toInt(), 135);
        QCOMPARE(t.property("accent").toString(), QStringLiteral("#123456")); // the old TV key
        QCOMPARE(t.property("glass").toBool(), true);
        QCOMPARE(t.property("is_light").toBool(), false);
    }

    // SC-001: every pair of look-rendering §4 for the three reference palettes.
    void every_pair_is_readable_data()
    {
        QTest::addColumn<QVariantMap>("values");
        for (const palette_t &p : reference_palettes())
            QTest::newRow(p.name) << p.values;
    }

    void every_pair_is_readable()
    {
        QFETCH(QVariantMap, values);
        const QJSValue t = call("theme_from", {m_js.toScriptValue(values)});
        const QJSValue pairs = call("contrast_pairs", {t});
        const int n = pairs.property("length").toInt();
        QVERIFY(n >= 7); // 7 with one background, 12 with a gradient
        QStringList failures;
        for (int i = 0; i < n; ++i) {
            const QJSValue p = pairs.property(i);
            const double c = contrast(p.property("fg").toString(), p.property("bg").toString());
            const double min = p.property("large").toBool() ? 3.0 : 4.5;
            if (c < min)
                failures << QStringLiteral("%1: %2 on %3 = %4 (< %5)")
                                .arg(p.property("name").toString(), p.property("fg").toString(), p.property("bg").toString())
                                .arg(c, 0, 'f', 2)
                                .arg(min);
        }
        QVERIFY2(failures.isEmpty(), qPrintable(failures.join(QStringLiteral("; "))));
    }

    // Every item loads with no QML warning, in each mode, on a light and a dark theme.
    void the_items_load_quietly_data()
    {
        QTest::addColumn<QVariantMap>("values");
        QTest::addColumn<QString>("mode");
        QTest::addColumn<bool>("glass");
        const QList<palette_t> p = reference_palettes();
        for (const char *mode : {"none", "linear", "radial"})
            for (bool glass : {true, false}) {
                QTest::addRow("dark %s glass=%d", mode, glass) << p[0].values << QString::fromLatin1(mode) << glass;
                QTest::addRow("light %s glass=%d", mode, glass) << p[1].values << QString::fromLatin1(mode) << glass;
            }
    }

    void the_items_load_quietly()
    {
        QFETCH(QVariantMap, values);
        QFETCH(QString, mode);
        QFETCH(bool, glass);
        values.insert(QStringLiteral("theme.glass"), glass);
        QTest::failOnWarning(QRegularExpression(QStringLiteral(".*")));
        static const QByteArray qml = R"(
import QtQuick
import BankQueue.Look
Item {
    id: root
    property var settings: ({})
    property string mode: "none"
    readonly property var theme: Look.theme_from(settings)
    anchors.fill: parent
    Gradient_fill {
        anchors.fill: parent
        mode: root.mode
        angle: 135
        radius: 12
        from_color: root.theme.background
        to_color: root.theme.background_end
    }
    Glass_card {
        objectName: "card"
        x: 20; y: 20; width: 200; height: 120
        theme: root.theme
        edge_width: 4
        edge_color: root.theme.accent
        glow: true
        Text { text: "A012"; color: root.theme.text }
    }
}
)";
        QQuickView view;
        view.resize(400, 300);
        QQmlComponent component(view.engine());
        component.setData(qml, QUrl::fromLocalFile(QStringLiteral(LOOK_JS ".items.qml")));
        QVERIFY2(component.isReady(), qPrintable(component.errorString()));
        QObject *obj = component.createWithInitialProperties({{QStringLiteral("settings"), values}, {QStringLiteral("mode"), mode}});
        QVERIFY2(obj, qPrintable(component.errorString()));
        auto *root = qobject_cast<QQuickItem *>(obj);
        root->setParentItem(view.contentItem());
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        QQuickItem *card = root->findChild<QQuickItem *>(QStringLiteral("card"));
        QVERIFY(card);
        QCOMPARE(card->width(), 200.0);
        delete obj;
    }

    void default_fonts_are_bundled()
    {
        const look_fonts::families_t f = look_fonts::load_defaults();
        QCOMPARE(f.latin, QStringLiteral("IBM Plex Sans"));
        QCOMPARE(f.arabic, QStringLiteral("IBM Plex Sans Arabic"));
        QVERIFY(QFontDatabase::families().contains(f.latin));
        QVERIFY(QFile::exists(QStringLiteral(":/fonts/LICENSE.txt")));
        // Loading twice registers nothing new.
        const int before = QFontDatabase::families().size();
        look_fonts::load_defaults();
        QCOMPARE(QFontDatabase::families().size(), before);
    }
};

QTEST_MAIN(tst_look)
#include "tst_look.moc"
