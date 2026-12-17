#include "main_window.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QScreen>
#include <QStackedLayout>
#include <QStandardPaths>
#include <QWindow>

#include "kiosk_view.h"
#include "setup_wizard.h"

main_window::main_window(const kiosk_config &config, QWidget *parent)
    : QWidget(parent)
    , m_config(config)
    , m_stack(new QStackedLayout(this))
{
    // Follow the primary screen if it changes (e.g. main monitor replugged).
    connect(qApp, &QGuiApplication::primaryScreenChanged, this, &main_window::place_on_primary_screen);
}

void main_window::start()
{
    if (QFile::exists(wizard_done_flag_path()) || qEnvironmentVariableIsSet("BQ_SKIP_WIZARD")) {
        show_kiosk();
        return;
    }
    show_wizard();
    place_on_primary_screen();
}

QString main_window::wizard_done_flag_path()
{
    // e.g. /home/kiosk/.local/share/ticket-reservation/wizard-done
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/wizard-done");
}

void main_window::show_wizard()
{
    auto *wizard = new setup_wizard(this);
    m_stack->addWidget(wizard);
    m_stack->setCurrentWidget(wizard);

    connect(wizard, &setup_wizard::finished, this, [this, wizard] {
        // Remember that the wizard ran; it never shows again.
        const QString flag = wizard_done_flag_path();
        QDir().mkpath(QFileInfo(flag).absolutePath());
        QFile file(flag);
        if (file.open(QIODevice::WriteOnly))
            file.close();

        // Remove the wizard completely: no way to go back.
        m_stack->removeWidget(wizard);
        wizard->deleteLater();
        show_kiosk();
    });
}

void main_window::show_kiosk()
{
    // The kiosk is its own (Qt Quick) window; this widget window is only
    // for the wizard.
    m_kiosk = new kiosk_view(m_config);
    m_kiosk->start();
    hide();
}

void main_window::place_on_primary_screen()
{
    if (m_kiosk)
        return; // the kiosk window places itself
    QScreen *primary = QGuiApplication::primaryScreen();
    if (!primary)
        return;
    if (!windowHandle())
        create();
    windowHandle()->setScreen(primary);
    // BQ_WINDOWED=1: a normal 1280x800 window, to try the kiosk on a desktop.
    if (qEnvironmentVariableIsSet("BQ_WINDOWED")) {
        resize(1280, 800);
        show();
        return;
    }
    // No setGeometry(primary->geometry()): inside bq-screen-manager the
    // "screen" is one output spanning every monitor (e.g. 3520x1080), and a
    // window that size runs off the bottom of the kiosk panel. Fullscreen
    // lets the compositor give the window the kiosk screen's size.
    showFullScreen();
}
