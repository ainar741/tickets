import QtQuick

// A touch button: a coloured block with one or two centred lines.
Rectangle {
    id: button

    property string text
    property string sub_text
    property color text_color
    property real font_px: 24
    signal clicked

    radius: Math.min(height, width) * 0.12
    opacity: tap.pressed ? 0.75 : 1
    Accessible.role: Accessible.Button
    Accessible.name: text

    Column {
        anchors.centerIn: parent
        width: parent.width - 2 * button.font_px
        spacing: button.font_px * 0.25

        Text {
            width: parent.width
            text: button.text
            color: button.text_color
            font.pixelSize: button.font_px
            font.bold: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            maximumLineCount: 2
            elide: Text.ElideRight
        }
        Text {
            width: parent.width
            visible: button.sub_text !== ""
            text: button.sub_text
            color: button.text_color
            font.pixelSize: button.font_px * 0.6
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
        }
    }

    TapHandler {
        id: tap
        onTapped: button.clicked()
    }
}
