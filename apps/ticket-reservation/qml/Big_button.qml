import QtQuick
import BankQueue.Look

// A touch button: the bank's primary surface, with its gradient (primary), or
// a glass card, with an optional coloured edge and glow. One or two centred
// lines and an optional icon, above the text (grid) or beside it (rows: list,
// large buttons).
Item {
    id: button

    property real u: 8
    property bool primary: false
    property color edge_color: "transparent"
    readonly property bool has_edge: edge_color.a > 0
    readonly property color text_color: primary ? kiosk.theme.text_on_primary : kiosk.theme.text

    property string text
    property string sub_text
    property string icon_url
    property bool icon_beside: false
    property real font_px: 24
    signal clicked

    readonly property bool has_icon: icon_url !== ""
    readonly property real icon_size: icon_beside ? Math.min(height * 0.6, font_px * 2.4) : font_px * 1.8

    readonly property real radius: 1.04 * u // 18 px at 1080p

    scale: tap.pressed ? 0.97 : 1
    Behavior on scale { NumberAnimation { duration: 120 } }
    Accessible.role: Accessible.Button
    Accessible.name: text

    Gradient_fill {
        anchors.fill: parent
        visible: button.primary
        radius: button.radius
        mode: kiosk.theme.gradient
        angle: kiosk.theme.gradient_angle
        from_color: kiosk.theme.primary
        to_color: kiosk.theme.primary_end
    }
    Glass_card {
        anchors.fill: parent
        visible: !button.primary
        theme: kiosk.theme
        radius: button.radius
        edge_color: button.edge_color
        edge_width: button.has_edge ? 0.4 * button.u : 0
        glow: button.has_edge
        // Soft: the glow also shows through the glass, behind the text.
        glow_color: Look.with_alpha(button.edge_color, 0.5)
        glow_blur: 0.6
    }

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
