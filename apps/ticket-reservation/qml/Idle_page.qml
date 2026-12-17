import QtQuick
import BankQueue.Look

// The bank's welcome screen after kiosk.idle_timeout_sec without a touch
// (kiosk.idle_screen): "logo" shows the logo, the bank's name and the
// welcome text on a glass card; "background" shows the welcome text on one
// over the background image (Main.qml draws the image). A tap anywhere
// wakes it; a language button wakes it in that language.
Item {
    id: page

    objectName: "idle_page"
    readonly property real u: Math.min(width, height * 1.6) / 100
    readonly property bool logo_mode: kiosk.idle_mode === "logo"

    TapHandler {
        onTapped: kiosk.wake()
    }

    Column {
        anchors.centerIn: parent
        width: parent.width - 10 * page.u
        spacing: 3 * page.u

        Glass_card {
            objectName: "idle_card"
            theme: kiosk.theme
            radius: 1.04 * page.u
            width: parent.width
            height: idle_texts.height + 6 * page.u

            Column {
                id: idle_texts
                anchors.centerIn: parent
                width: parent.width - 8 * page.u
                spacing: 2 * page.u

                Image {
                    objectName: "idle_logo"
                    anchors.horizontalCenter: parent.horizontalCenter
                    visible: page.logo_mode && kiosk.logo_url !== ""
                    source: visible ? kiosk.logo_url : ""
                    height: 22 * page.u
                    sourceSize.height: Math.ceil(height) // an SVG is drawn at the size it is shown
                    width: Math.min(implicitWidth * height / Math.max(1, implicitHeight), parent.width)
                    fillMode: Image.PreserveAspectFit
                    asynchronous: true
                }
                Text {
                    width: parent.width
                    visible: page.logo_mode && text !== ""
                    text: kiosk.brand_name
                    color: kiosk.theme.text
                    font.family: kiosk.font_family
                    font.pixelSize: 6 * page.u
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }
                Text {
                    objectName: "idle_welcome"
                    width: parent.width
                    text: kiosk.welcome_text
                    color: kiosk.theme.text
                    font.family: kiosk.font_family
                    font.pixelSize: 7 * page.u
                    font.bold: !page.logo_mode
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }
            }
        }
        Text {
            width: parent.width
            visible: kiosk.languages.length > 0
            text: kiosk.tx["kiosk.choose_language"]
            color: kiosk.theme.text
            font.family: kiosk.font_family
            font.pixelSize: 3.4 * page.u
            horizontalAlignment: Text.AlignHCenter
        }
        Language_bar {
            anchors.horizontalCenter: parent.horizontalCenter
            u: page.u * 1.3
        }
    }
}
