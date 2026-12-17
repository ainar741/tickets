#include <QBuffer>
#include <QImage>
#include <QJsonArray>
#include <QTemporaryFile>
#include <QTest>

#include "fixtures.h"
#include "ticket_printer.h"

class tst_ticket_printer : public QObject
{
    Q_OBJECT

private slots:
    void starts_with_init_and_ends_with_cut()
    {
        const QByteArray b = ticket_printer::build(live_fixture(), ticket_fixture());
        QVERIFY(b.startsWith(QByteArray("\x1b\x40\x1b\x74\x10", 5)));
        QVERIFY(b.endsWith(QByteArray("\x1d\x56\x42\x03", 4)));
    }

    void prints_the_blocks_in_both_ticket_languages()
    {
        const QByteArray b = ticket_printer::build(live_fixture(), ticket_fixture());
        QVERIFY(b.contains("Banque Test / Test Bank"));
        QVERIFY(b.contains("Agence principale / Main branch"));
        QVERIFY(b.contains("A007"));
        QVERIFY(b.contains("Caisse")); // the service has no English name: French
        QVERIFY(b.contains("Personnes avant vous : 4")); // position 5 = 4 ahead
        QVERIFY(b.contains("Attente estim\xe9" "e : 21 min")); // 1250 s, Latin-1
        QVERIFY(b.contains("Merci de votre patience / Thank you for waiting"));
    }

    void never_prints_arabic()
    {
        QJsonObject live = live_fixture();
        QJsonObject settings = live.value(QLatin1String("settings")).toObject();
        settings.insert(QStringLiteral("ticket.languages"), QJsonArray{QStringLiteral("ar"), QStringLiteral("fr")});
        live.insert(QStringLiteral("settings"), settings);
        const QByteArray b = ticket_printer::build(live, ticket_fixture());
        QVERIFY(!b.contains("?\?")); // Arabic would print as '?'
        QVERIFY(b.contains("Agence principale"));
        QVERIFY(!b.contains("Main branch"));
    }

    void encodes_the_printers_code_page_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<QByteArray>("bytes");
        QTest::newRow("ascii") << QStringLiteral("A007") << QByteArray("A007");
        QTest::newRow("latin-1") << QStringLiteral("é à ç") << QByteArray("\xe9 \xe0 \xe7");
        QTest::newRow("apostrophe") << QStringLiteral("l’agence") << QByteArray("l\x92" "agence");
        QTest::newRow("euro, oe") << QStringLiteral("€œŒ") << QByteArray("\x80\x9c\x8c");
        QTest::newRow("quotes, dashes, dots") << QStringLiteral("“”‘–—…") << QByteArray("\x93\x94\x91\x96\x97\x85");
        QTest::newRow("arabic") << QStringLiteral("رقم") << QByteArray("???");
        QTest::newRow("emoji is one character") << QStringLiteral("a😀b") << QByteArray("a?b");
        // 0x81 is a hole in WPC1252: the C1 control U+0081 has no place there.
        QTest::newRow("c1 control") << QString(QChar(0x81)) << QByteArray("?");
    }

    void encodes_the_printers_code_page()
    {
        QFETCH(QString, text);
        QFETCH(QByteArray, bytes);
        QCOMPARE(ticket_printer::cp1252(text), bytes);
    }

    void prints_the_typographic_apostrophe()
    {
        QJsonObject live = live_fixture();
        QJsonObject settings = live.value(QLatin1String("settings")).toObject();
        settings.insert(QStringLiteral("ticket.footer_text"),
                     QJsonObject{{QStringLiteral("fr"), QStringLiteral("Merci, à bientôt dans l’agence")},
                                 {QStringLiteral("en"), QStringLiteral("Thank you")}});
        live.insert(QStringLiteral("settings"), settings);
        const QByteArray b = ticket_printer::build(live, ticket_fixture());
        QVERIFY(b.contains("bient\xf4t dans l\x92" "agence"));
    }

    void follows_ticket_fields_order_and_choice()
    {
        QJsonObject live = live_fixture();
        QJsonObject settings = live.value(QLatin1String("settings")).toObject();
        settings.insert(QStringLiteral("ticket.fields"), QJsonArray{QStringLiteral("service"), QStringLiteral("number")});
        live.insert(QStringLiteral("settings"), settings);
        const QByteArray b = ticket_printer::build(live, ticket_fixture());
        QVERIFY(b.indexOf("Caisse") < b.indexOf("A007"));
        QVERIFY(!b.contains("Bienvenue"));
        QVERIFY(!b.contains(QByteArray("\x1d\x28\x6b", 3))); // no QR
    }

    void qr_content_is_filled()
    {
        QCOMPARE(ticket_printer::qr_text(live_fixture(), ticket_fixture()), QStringLiteral("main-A-A007-42"));
        const QByteArray b = ticket_printer::build(live_fixture(), ticket_fixture());
        QVERIFY(b.contains(QByteArray("\x31\x50\x30", 3) + "main-A-A007-42"));
    }

    void logo_is_a_raster_no_wider_than_the_paper()
    {
        QImage logo(1000, 10, QImage::Format_ARGB32);
        logo.fill(Qt::black);
        QJsonObject live = live_fixture();
        QJsonObject settings = live.value(QLatin1String("settings")).toObject();
        settings.insert(QStringLiteral("ticket.fields"), QJsonArray{QStringLiteral("logo")});
        settings.insert(QStringLiteral("ticket.paper_width_mm"), QStringLiteral("58"));
        live.insert(QStringLiteral("settings"), settings);
        const QByteArray b = ticket_printer::build(live, ticket_fixture(), logo);
        const qsizetype at = b.indexOf(QByteArray("\x1d\x76\x30\x00", 4));
        QVERIFY(at > 0);
        const int row_bytes = uchar(b[at + 4]) | (uchar(b[at + 5]) << 8);
        QVERIFY(row_bytes * 8 <= 384);
    }

    void an_svg_logo_is_drawn_at_the_printed_width()
    {
        // As drawing tools export it: no size, a viewBox, colours in <style>.
        const QImage logo = ticket_printer::read_logo("<?xml version='1.0'?>"
            "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 40 10'><style type='text/css'>.a{fill:#102030;}</style>"
            "<rect class='a' width='20' height='10'/></svg>");
        QCOMPARE(logo.size(), QSize(384, 96));
        QCOMPARE(logo.pixelColor(20, 48), QColor(0x10, 0x20, 0x30));
        QCOMPARE(logo.pixelColor(300, 48).alpha(), 0); // paper stays white

        QImage png(50, 20, QImage::Format_ARGB32);
        png.fill(Qt::black);
        QByteArray bytes;
        QBuffer buffer(&bytes);
        QVERIFY(buffer.open(QIODevice::WriteOnly) && png.save(&buffer, "PNG"));
        QCOMPARE(ticket_printer::read_logo(bytes).size(), QSize(50, 20)); // a PNG keeps its size
        QVERIFY(ticket_printer::read_logo("nonsense").isNull());
    }

    void wraps_long_lines()
    {
        const QStringList lines = ticket_printer::wrap(QStringLiteral("un deux trois quatre cinq six"), 10);
        for (const QString &l : lines)
            QVERIFY(l.size() <= 10);
        QCOMPARE(lines.join(QLatin1Char(' ')), QStringLiteral("un deux trois quatre cinq six"));
    }

    void sends_to_a_file_and_fails_on_a_bad_device()
    {
        QTemporaryFile f;
        QVERIFY(f.open());
        QVERIFY(ticket_printer::send(f.fileName(), "abc"));
        QCOMPARE(f.readAll(), QByteArray("abc"));
        QVERIFY(!ticket_printer::send(QStringLiteral("/nonexistent/dir/lp0"), "abc"));
        QVERIFY(!ticket_printer::send(QString(), "abc"));
    }
};

QTEST_GUILESS_MAIN(tst_ticket_printer)
#include "tst_ticket_printer.moc"
