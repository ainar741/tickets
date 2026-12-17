#pragma once

#include <QByteArray>
#include <QImage>
#include <QJsonObject>
#include <QString>

// Builds the printed ticket as ESC/POS bytes (the common thermal printer
// language) and sends it to the printer device.
//
// The blocks and their order come from ticket.fields; texts from /live
// (ticket.* texts in ticket.languages: French and/or English, never
// Arabic); paper width from ticket.paper_width_mm (58 mm: 32 characters,
// 384 dots; 80 mm: 48 characters, 576 dots).
namespace ticket_printer {

// The ticket's bytes. ticket is the POST /tickets answer; logo is the
// ticket.logo asset (null image: no logo block).
QByteArray build(const QJsonObject &live, const QJsonObject &ticket, const QImage &logo = {});

// The ticket.logo file as an image. An SVG is drawn as wide as the widest
// paper prints it, whatever size it declares; build() narrows it for 58 mm.
QImage read_logo(const QByteArray &file);

// Text in the printer's code page, WPC1252 (selected with ESC t 16): Latin-1
// plus the 0x80-0x9F characters such as ’ € œ. A character the code page
// lacks (Arabic, emoji) becomes one '?'.
QByteArray cp1252(const QString &s);

// Writes bytes to the printer device (or file). Returns false when it
// can't be opened or written.
bool send(const QString &device, const QByteArray &bytes);

// The QR content: ticket.qr_content with {ticketId}, {number},
// {branchCode}, {serviceCode} and {issuedAt} filled.
QString qr_text(const QJsonObject &live, const QJsonObject &ticket);

// Text wrapped to width characters, words kept whole when they fit.
QStringList wrap(const QString &text, int width);

} // namespace ticket_printer
