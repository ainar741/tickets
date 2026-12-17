import QtQuick
import BankQueue.Look

// One service in the waiting area: its letter on the service colour, the people
// waiting beside a person, and below, the estimated time beside a clock.
Glass_card {
    id: tile

    property string letter: ""
    property string service_color: ""
    property int waiting_count: 0
    property int estimated_wait_min: -1    // below 1: the server has no estimate
    property bool show_waiting: true
    property bool show_estimate: false
    property string minutes: ""
    property string minutes_font: tv.font_latin
    property real unit: 32

    readonly property color badge_color: service_color || theme.accent
    readonly property real side: unit * 0.15

    radius: unit * 0.25
    shadow: false
    border_width: 2
    border_color: badge_color

    Column {
        id: lines
        objectName: "tile_content"
        anchors.centerIn: parent
        spacing: tile.unit * 0.08

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            height: tile.unit * 0.7
            spacing: tile.unit * 0.15
            Rectangle {
                width: Math.max(height, badge_text.implicitWidth + tile.unit * 0.2)
                height: parent.height
                radius: tile.unit * 0.15
                color: tile.badge_color
                Text {
                    id: badge_text
                    anchors.centerIn: parent
                    text: tile.letter
                    color: Look.contrast(tile.badge_color, "#FFFFFF") >= Look.contrast(tile.badge_color, "#1A1A1A") ? "#FFFFFF" : "#1A1A1A"
                    font.family: tv.font_latin
                    font.pixelSize: tile.unit * 0.5
                    font.weight: Font.Black
                }
            }
            Waiting_icon {
                anchors.verticalCenter: parent.verticalCenter
                visible: tile.show_waiting
                kind: "people"
                size: tile.unit * 0.4
                color: tile.theme.text
            }
            Text {
                objectName: "tile_count"
                anchors.verticalCenter: parent.verticalCenter
                visible: tile.show_waiting
                width: Math.min(implicitWidth, tile.width - 2 * tile.side - x)
                text: tile.waiting_count
                color: tile.theme.text
                font.family: tv.font_latin
                font.pixelSize: tile.unit * 0.55
                font.weight: Font.Bold
                fontSizeMode: Text.HorizontalFit
                minimumPixelSize: 8
            }
        }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            height: tile.unit * 0.5
            spacing: tile.unit * 0.12
            visible: tile.show_estimate
            Waiting_icon {
                anchors.verticalCenter: parent.verticalCenter
                kind: "clock"
                size: tile.unit * 0.36
                color: tile.theme.text
            }
            Text {
                objectName: "tile_estimate"
                anchors.verticalCenter: parent.verticalCenter
                width: Math.min(implicitWidth, tile.width - 2 * tile.side - x)
                text: tile.estimated_wait_min > 0 ? "~" + tile.estimated_wait_min + " " + tile.minutes : "—"
                color: tile.theme.text
                font.family: tile.minutes_font
                font.pixelSize: tile.unit * 0.4
                font.weight: Font.DemiBold
                fontSizeMode: Text.HorizontalFit
                minimumPixelSize: 8
            }
        }
    }
}
