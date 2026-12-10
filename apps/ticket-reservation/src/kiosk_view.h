#pragma once

#include <QHash>
#include <QQuickView>

#include "config.h"

class api_client;
class kiosk_model;

// The kiosk's window: qml/Main.qml drawing a kiosk_model, full screen on the
// primary screen. It connects the model to the server (api_client) and to
// the printer (ticket_printer).
//
// Headless runs for tests (QT_QPA_PLATFORM=offscreen):
//   BQ_SCREENSHOT_START=<file.png>  save the start page once /live is read, quit
//   BQ_AUTO_SERVICE=<service code>  take a ticket (normal priority), then
//   BQ_SCREENSHOT=<file.png>        save the result (or message) page, quit
//   BQ_SCREENSHOT_IDLE=<file.png>   save the idle screen once it shows, quit
//   BQ_KIOSK_LANG=<ar|fr|en>        start in this language
//   BQ_WINDOWED=1                   a 1024x768 window instead of full screen
class kiosk_view : public QQuickView
{
    Q_OBJECT

public:
    explicit kiosk_view(const kiosk_config &config, QWindow *parent = nullptr);

    void start();

protected:
    bool event(QEvent *event) override;

private:
    void place_on_primary_screen();
    void load_fonts();
    void print(const QJsonObject &ticket, std::function<void(bool)> done);
    void autotest_step();
    void save_and_quit(const QString &file);

    kiosk_config m_config;
    api_client *m_api;
    kiosk_model *m_model;
    bool m_autotest_started = false;
    bool m_autotest_done = false;
    bool m_lang_set = false;
    QHash<QString, QString> m_font_families; // font file -> family
};
