import QtQuick
import BankQueue.Look
import "Strings.js" as S

// Current call on top (or on the left when the panel is wide), then the recent
// calls: one row per service (per_service) or the last N calls (global), then
// the waiting counts per service. Rows and chips are glass cards; the service
// colour marks their edge, never the text, so any palette stays readable.
Item {
    id: root

    property var theme: ({})
    readonly property var s: tv.settings
    readonly property bool wide: width > height * 1.8
    readonly property bool per_service: s["display.recent_calls_mode"] !== "global"
    readonly property bool show_waiting: s["display.show_waiting_count"] !== false
    readonly property bool show_estimate: s["display.show_estimated_wait"] === true
    // Height of the zone below (or beside) the current call, and one "unit"
    // sized so that the header, every row and the waiting line always fit.
    readonly property real list_height: wide ? height : height * 0.58
    readonly property real list_width: wide ? width * 0.58 : width
    readonly property int rows: Math.max(1, tv.calls.count)
    readonly property bool waiting_line: (show_waiting || show_estimate) && tv.queues.count > 0
    readonly property real unit: Math.min(list_height / (1.2 + rows * 1.35 + (waiting_line ? 1.4 : 0)), list_width / 12)
    // Counter numbers on glass: the accent only where it is readable on the page.
    readonly property color number_ink: Look.number_color(theme.accent, Look.background_ends(theme), theme.text)

    CurrentCall {
        id: current
        objectName: "current_call"
        theme: root.theme
        x: 0
        y: 0
        width: root.wide ? root.width * 0.42 : root.width
        height: root.wide ? root.height : root.height * 0.42
    }

    Column {
        id: list
        objectName: "recent_list"
        x: root.wide ? current.width + root.unit * 0.5 : 0
        y: root.wide ? 0 : current.height + root.unit * 0.5
        width: root.width - x
        spacing: root.unit * 0.2

        I18nLabel {
            objectName: "recent_heading"
            width: list.width
            height: root.unit * 0.9
            texts: S.labels.recent_calls
            pixel_size: root.unit * 0.55
            weight: Font.DemiBold
            color: root.theme.text
        }

        Repeater {
            model: tv.calls
            delegate: Glass_card {
                id: row_item
                required property int index
                required property string letter
                required property var service_name
                required property string service_color
                required property var number
                required property var counter_number
                readonly property bool has_call: number !== undefined && number !== ""
                readonly property bool is_current: has_call && tv.highlight && tv.current_call
                                                  && tv.current_call.number === number
                readonly property color ink: is_current ? root.theme.text_on_accent : root.theme.text
                objectName: "call_row_" + index
                theme: root.theme
                width: list.width
                height: root.unit * 1.15
                radius: height * 0.22
                shadow: false
                glow: is_current
                edge_color: is_current ? root.theme.text_on_accent : (service_color || root.theme.accent)
                edge_width: root.unit * 0.18

                Rectangle { // the live call: an accent fill over the glass
                    anchors.fill: parent
                    visible: row_item.is_current
                    radius: row_item.radius
                    color: root.theme.accent
                    z: -1
                }
                I18nLabel {
                    visible: root.per_service
                    anchors { left: parent.left; leftMargin: root.unit * 0.6; verticalCenter: parent.verticalCenter }
                    width: parent.width * 0.4
                    alignment: Text.AlignLeft
                    texts: row_item.service_name
                    stacked: true
                    pixel_size: root.unit * 0.36
                    color: row_item.ink
                }
                Text {
                    objectName: "row_number"
                    anchors { verticalCenter: parent.verticalCenter; horizontalCenter: parent.horizontalCenter
                              horizontalCenterOffset: root.per_service ? parent.width * 0.08 : -parent.width * 0.15 }
                    text: row_item.has_call ? row_item.number : "—"
                    color: row_item.ink
                    font.family: tv.font_latin
                    font.pixelSize: root.unit * 0.75
                    font.weight: Font.Bold
                }
                Text {
                    anchors { verticalCenter: parent.verticalCenter; right: parent.right; rightMargin: root.unit * 0.6 }
                    text: row_item.has_call ? "➜ " + row_item.counter_number : ""
                    color: row_item.is_current ? row_item.ink : root.number_ink
                    font.family: tv.font_latin
                    font.pixelSize: root.unit * 0.75
                    font.weight: Font.Bold
                }
            }
        }
    }

    // Waiting people per service, on one line under the list.
    Row {
        id: waiting
        objectName: "waiting"
        visible: root.waiting_line
        anchors { left: list.left; right: parent.right; bottom: parent.bottom }
        height: root.unit * 1.1
        spacing: root.unit * 0.3
        readonly property real chip_width: (width - (waiting_title.visible ? waiting_title.width : 0) - spacing * tv.queues.count)
                                           / Math.max(1, tv.queues.count)

        I18nLabel {
            id: waiting_title
            anchors.verticalCenter: parent.verticalCenter
            texts: S.labels.waiting
            stacked: true
            width: root.unit * 3
            alignment: Text.AlignLeft
            pixel_size: root.unit * 0.34
            color: root.theme.text
            visible: root.show_waiting
        }
        Repeater {
            model: tv.queues
            delegate: Glass_card {
                required property string letter
                required property string service_color
                required property int waiting_count
                required property int estimated_wait_min
                theme: root.theme
                width: waiting.chip_width
                height: waiting.height
                radius: height / 2
                shadow: false
                border_width: 2
                border_color: service_color || root.theme.accent
                Row {
                    anchors.centerIn: parent
                    spacing: root.unit * 0.25
                    Text { text: letter; color: root.theme.text; font.family: tv.font_latin; font.pixelSize: root.unit * 0.55; font.weight: Font.Black }
                    Text {
                        visible: root.show_waiting
                        anchors.verticalCenter: parent.verticalCenter
                        text: waiting_count
                        color: root.theme.text
                        font.family: tv.font_latin
                        font.pixelSize: root.unit * 0.55
                        font.weight: Font.Bold
                    }
                    Text {
                        visible: root.show_estimate && estimated_wait_min > 0
                        anchors.verticalCenter: parent.verticalCenter
                        text: "~" + estimated_wait_min + "'"
                        color: root.theme.text; opacity: 0.8
                        font.family: tv.font_latin
                        font.pixelSize: root.unit * 0.4
                    }
                }
            }
        }
    }
}
