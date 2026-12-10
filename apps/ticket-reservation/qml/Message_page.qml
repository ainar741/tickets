import QtQuick

// Why no ticket was issued (closed, daily limit, offline...), for a few
// seconds, then back to the start.
Item {
    id: page

    readonly property real u: Math.min(width, height * 1.6) / 100

    Text {
        objectName: "message"
        anchors.centerIn: parent
        width: parent.width - 10 * page.u
        text: kiosk.message_text
        color: kiosk.theme.text
        font.family: kiosk.font_family
        font.pixelSize: 5 * page.u
        font.bold: true
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
    }
}
