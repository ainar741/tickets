import QtQuick
import BankQueue.Look

// Why no ticket was issued (closed, daily limit, offline...), for a few
// seconds, then back to the start.
Item {
    id: page

    readonly property real u: Math.min(width, height * 1.6) / 100

    Glass_card {
        objectName: "message_card"
        anchors.centerIn: parent
        theme: kiosk.theme
        radius: 1.04 * page.u
        width: parent.width - 10 * page.u
        height: message.implicitHeight + 10 * page.u
    }
    Text {
        id: message
        objectName: "message"
        anchors.centerIn: parent
        width: parent.width - 18 * page.u
        text: kiosk.message_text
        color: kiosk.theme.text
        font.family: kiosk.font_family
        font.pixelSize: 5 * page.u
        font.bold: true
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
    }
}
