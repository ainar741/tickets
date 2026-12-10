#include <QTest>

#include "catalog.h"
#include "fixtures.h"
#include "texts.h"

class tst_texts : public QObject
{
    Q_OBJECT

private slots:
    void fills_placeholders()
    {
        QCOMPARE(texts::text(live_fixture(), QStringLiteral("kiosk.people_waiting"), QStringLiteral("en"),
                             {{QStringLiteral("count"), QStringLiteral("4")}}),
                 QStringLiteral("4 waiting"));
    }

    void defaults_come_from_the_contract_before_any_read()
    {
        const QJsonObject empty;
        QCOMPARE(texts::setting(empty, QStringLiteral("kiosk.template")).toString(), QStringLiteral("grid"));
        QCOMPARE(texts::setting(empty, QStringLiteral("theme.primary")).toString(), QStringLiteral("#0B3D91"));
        QCOMPARE(texts::text(empty, QStringLiteral("kiosk.offline"), QStringLiteral("en")),
                 QStringLiteral("Connection lost, please wait"));
        QCOMPARE(texts::text(empty, QStringLiteral("kiosk.ok"), QStringLiteral("ar")), QStringLiteral("حسناً"));
    }

    void the_server_value_wins_over_the_default()
    {
        QCOMPARE(texts::setting(kiosk_live_fixture(), QStringLiteral("theme.primary")).toString(), QStringLiteral("#112233"));
        QCOMPARE(texts::text(kiosk_live_fixture(), QStringLiteral("kiosk.choose_service"), QStringLiteral("en")),
                 QStringLiteral("Choose a service"));
    }

    void a_missing_language_takes_the_contract_text_in_that_language_first()
    {
        // /live has no Arabic for kiosk.choose_service; the contract has.
        QCOMPARE(texts::text(kiosk_live_fixture(), QStringLiteral("kiosk.choose_service"), QStringLiteral("ar")),
                 catalog::text_default(QStringLiteral("kiosk.choose_service"), QStringLiteral("ar")));
        QVERIFY(!catalog::text_default(QStringLiteral("kiosk.choose_service"), QStringLiteral("ar")).isEmpty());
    }

    void language_labels_are_in_their_own_language()
    {
        QCOMPARE(catalog::language_label(QStringLiteral("ar")), QStringLiteral("العربية"));
        QCOMPARE(catalog::language_label(QStringLiteral("fr")), QStringLiteral("Français"));
        QCOMPARE(catalog::language_label(QStringLiteral("en")), QStringLiteral("English"));
        QCOMPARE(catalog::language_label(QStringLiteral("xx")), QStringLiteral("xx"));
    }

    void falls_back_to_french_then_to_the_key()
    {
        QCOMPARE(texts::text(live_fixture(), QStringLiteral("ticket.number"), QStringLiteral("ar")), QStringLiteral("Votre numéro"));
        QCOMPARE(texts::text(live_fixture(), QStringLiteral("nope.key"), QStringLiteral("fr")), QStringLiteral("nope.key"));
    }

    void localized_names()
    {
        const QJsonValue name = live_fixture().value(QLatin1String("branch")).toObject().value(QLatin1String("name"));
        QCOMPARE(texts::localized(name, QStringLiteral("ar")), QStringLiteral("الوكالة الرئيسية"));
        QCOMPARE(texts::localized(QJsonObject{{QStringLiteral("fr"), QStringLiteral("Caisse")}}, QStringLiteral("en")),
                 QStringLiteral("Caisse"));
    }
};

QTEST_GUILESS_MAIN(tst_texts)
#include "tst_texts.moc"
