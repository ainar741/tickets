import QtQuick
import QtQuick.Window
import BankQueue.Look

// bq-tv main window, in the bank's look (specs/004-look-refresh): the page in
// the bank's background colour or gradient with its background image, a glass
// header (logo, branch, clock, offline dot), the content in one of the five
// layouts (display.layout), the ticker band, and the overlays.
Window {
    id: win

    readonly property var s: tv.settings
    // The effective theme (data-model §2); the TV's old colour keys still count.
    readonly property var theme: Look.theme_from(s, tv.default_settings, {
        "theme.primary": "display.primary_color",
        "theme.accent": "display.accent_color"
    })
    readonly property string layout: s["display.layout"] || "adsLeft"
    readonly property real ad_ratio: Math.max(0, Math.min(80, s["display.ad_ratio_percent"] !== undefined
                                                         ? s["display.ad_ratio_percent"] : 60)) / 100
    readonly property real unit: height / 100 // 1 % of the screen height
    // Shared by every I18nLabel so alternating languages switch together.
    property int alt_index: 0

    width: 1920
    height: 1080
    visible: true
    visibility: Qt.platform.pluginName === "offscreen" ? Window.Windowed : Window.FullScreen
    color: theme.background
    title: "bq-tv"

    Timer {
        interval: Math.max(3, win.s["display.alternate_interval_sec"] || 8) * 1000
        running: true
        repeat: true
        onTriggered: win.alt_index++
    }

    // ------------------------------------------------------------ page
    Gradient_fill {
        anchors.fill: parent
        mode: win.theme.gradient
        angle: win.theme.gradient_angle
        from_color: win.theme.background
        to_color: win.theme.background_end
    }
    Image {
        id: background
        objectName: "background"
        anchors.fill: parent
        visible: source != ""
        source: tv.background_url
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
    }
    Rectangle {
        // keeps text readable over a busy photo
        anchors.fill: parent
        visible: background.visible
        color: Look.with_alpha(win.theme.background, 0.35)
    }

    // ------------------------------------------------------------ header
    Glass_card {
        id: header
        objectName: "header"
        theme: win.theme
        anchors { top: parent.top; left: parent.left; right: parent.right; margins: win.unit * 1.5 }
        height: win.height * 0.1
        radius: win.unit * 1.8
        border_width: 2

        Image {
            id: logo
            objectName: "logo"
            anchors { left: parent.left; leftMargin: header.height * 0.3; verticalCenter: parent.verticalCenter }
            height: header.height * 0.66
            width: visible ? Math.min(implicitWidth * height / Math.max(1, implicitHeight), header.width * 0.2) : 0
            visible: source != "" && status === Image.Ready
            source: tv.logo_url
            sourceSize.height: Math.ceil(height) // an SVG is drawn at the size it is shown
            fillMode: Image.PreserveAspectFit
            asynchronous: true
        }
        I18nLabel {
            objectName: "branch_name"
            anchors { left: logo.right; leftMargin: header.height * (logo.visible ? 0.3 : 0); right: status_row.left
                      rightMargin: header.height * 0.3; verticalCenter: parent.verticalCenter }
            texts: tv.branch_name
            color: win.theme.text
            pixel_size: header.height * 0.36
            weight: Font.DemiBold
            alignment: Text.AlignLeft
        }
        Row {
            id: status_row
            anchors { right: parent.right; rightMargin: header.height * 0.3; verticalCenter: parent.verticalCenter }
            spacing: header.height * 0.4
            OfflineDot {
                anchors.verticalCenter: parent.verticalCenter
                theme: win.theme
                size: header.height * 0.26
            }
            Clock {
                anchors.verticalCenter: parent.verticalCenter
                visible: win.s["display.show_clock"] !== false
                color: win.theme.text
                pixel_size: header.height * 0.5
            }
        }
    }

    // ------------------------------------------------------------ ticker
    Ticker {
        id: ticker
        objectName: "ticker"
        theme: win.theme
        anchors { bottom: parent.bottom; left: parent.left; right: parent.right; margins: has_content ? win.unit * 1.5 : 0 }
        height: has_content ? win.height * 0.065 : 0
        visible: has_content
    }

    // ------------------------------------------------------------ content
    Item {
        id: content
        anchors { top: header.bottom; bottom: ticker.visible ? ticker.top : parent.bottom; left: parent.left; right: parent.right
                  margins: win.unit * 1.5 }

        readonly property bool show_ads: win.layout !== "callsOnly"
        readonly property bool side_ads: win.layout === "adsLeft" || win.layout === "adsRight"
        readonly property real gap: win.unit * 1.5
        readonly property real ad_w: side_ads ? width * win.ad_ratio : width
        readonly property real ad_h: win.layout === "adsTop" ? height * win.ad_ratio : height

        AdPanel {
            id: ads
            objectName: "ad_panel"
            theme: win.theme
            visible: content.show_ads
            x: win.layout === "adsRight" ? content.width - width : 0
            y: 0
            width: content.ad_w
            height: content.ad_h
            radius: win.layout === "adsFullscreen" ? 0 : win.unit * 2
        }

        CallsPanel {
            id: calls
            objectName: "calls_panel"
            theme: win.theme
            visible: win.layout !== "adsFullscreen"
            x: win.layout === "adsLeft" ? content.ad_w + content.gap : 0
            y: win.layout === "adsTop" ? content.ad_h + content.gap : 0
            width: content.side_ads ? content.width - content.ad_w - content.gap : content.width
            height: win.layout === "adsTop" ? content.height - content.ad_h - content.gap : content.height
        }

        // Full-screen ads: the call appears over the ad while it is highlighted.
        CurrentCall {
            objectName: "fullscreen_call"
            theme: win.theme
            visible: win.layout === "adsFullscreen" && tv.highlight
            anchors.centerIn: parent
            width: parent.width * 0.6
            height: parent.height * 0.6
        }
    }

    // ------------------------------------------------------------ overlays
    // No state yet (first start, server not reached).
    Item {
        objectName: "connecting"
        anchors.fill: parent
        visible: !tv.has_state
        Gradient_fill {
            anchors.fill: parent
            mode: win.theme.gradient
            angle: win.theme.gradient_angle
            from_color: win.theme.background
            to_color: win.theme.background_end
        }
        Glass_card {
            theme: win.theme
            anchors.centerIn: parent
            width: parent.width * 0.7
            height: parent.height * 0.5
            radius: win.unit * 2.5
            border_width: 2
            Column {
                anchors.centerIn: parent
                spacing: win.height * 0.03
                width: parent.width * 0.9
                I18nLabel {
                    width: parent.width
                    stacked: true
                    texts: tv.texts["tv.connecting"]
                    color: win.theme.text
                    pixel_size: win.height * 0.05
                }
                I18nLabel {
                    visible: !tv.branch_configured
                    width: parent.width
                    stacked: true
                    texts: tv.texts["tv.no_branch"]
                    color: win.theme.text
                    weight: Font.Bold
                    pixel_size: win.height * 0.035
                }
                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    text: tv.server_url + "\n" + tv.display_key
                    color: win.theme.text
                    opacity: 0.75
                    font.family: tv.font_latin
                    font.pixelSize: win.height * 0.025
                }
            }
        }
    }

    // display.command identify: who am I?
    Glass_card {
        objectName: "identify"
        theme: win.theme
        anchors.centerIn: parent
        visible: tv.identifying
        width: parent.width * 0.6
        height: parent.height * 0.45
        radius: win.unit * 2.5
        border_width: 4
        border_color: win.theme.accent
        edge_color: win.theme.accent
        edge_width: win.unit
        glow: true
        Column {
            anchors.centerIn: parent
            spacing: win.height * 0.02
            Text { anchors.horizontalCenter: parent.horizontalCenter; text: tv.display_info.name || "—"; color: win.theme.text; font.family: tv.font_latin; font.pixelSize: win.height * 0.08; font.weight: Font.Black }
            Text { anchors.horizontalCenter: parent.horizontalCenter; text: tv.display_info.location || ""; color: win.theme.text; font.family: tv.font_latin; font.pixelSize: win.height * 0.045 }
            Text { anchors.horizontalCenter: parent.horizontalCenter; text: tv.display_key; color: win.theme.text; opacity: 0.8; font.pixelSize: win.height * 0.03; font.family: "monospace" }
        }
    }
}
