import QtQuick

// A touch button: a coloured block with one or two centred lines and an
// optional icon, above the text (grid) or beside it (rows: list, large
// buttons).
Rectangle {
    id: button

    property string text
    property string sub_text
    property string icon_url
    property bool icon_beside: false
    property color text_color
    property real font_px: 24
    signal clicked

    readonly property bool has_icon: icon_url !== ""
    readonly property real icon_size: icon_beside ? Math.min(height * 0.6, font_px * 2.4) : font_px * 1.8

    radius: Math.min(height, width) * 0.12
    opacity: tap.pressed ? 0.75 : 1
    Accessible.role: Accessible.Button
    Accessible.name: text

    Row {
        anchors.centerIn: parent
        spacing: button.font_px * 0.6

        Image {
            anchors.verticalCenter: parent.verticalCenter
            visible: button.has_icon && button.icon_beside
            source: visible ? button.icon_url : ""
            width: button.icon_size
            height: width
            sourceSize.height: height
            fillMode: Image.PreserveAspectFit
            asynchronous: true
        }

        Column {
            anchors.verticalCenter: parent.verticalCenter
            width: button.width - 2 * button.font_px
                   - (button.has_icon && button.icon_beside ? button.icon_size + parent.spacing : 0)
            spacing: button.font_px * 0.25

            Image {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: button.has_icon && !button.icon_beside
                source: visible ? button.icon_url : ""
                width: button.icon_size
                height: width
                sourceSize.height: height
                fillMode: Image.PreserveAspectFit
                asynchronous: true
            }
            Text {
                width: parent.width
                text: button.text
                color: button.text_color
                font.family: kiosk.font_family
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
                font.family: kiosk.font_family
                font.pixelSize: button.font_px * 0.6
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideRight
            }
        }
    }

    TapHandler {
        id: tap
        onTapped: button.clicked()
    }
}
