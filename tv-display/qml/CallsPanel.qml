import QtQuick
import BankQueue.Look
import "Strings.js" as S

// Current call on top (or on the left when the panel is wide), then the recent
// calls: one row per service (per_service) or the last N calls (global), then
// the people waiting per service. Rows and tiles are glass cards; the service
// colour marks their edge, never the text, so any palette stays readable.
Item {
    id: root

    property var theme: ({})
    readonly property var s: tv.settings
    readonly property bool wide: width > height * 1.8
    readonly property bool per_service: s["display.recent_calls_mode"] !== "global"
    readonly property bool show_waiting: s["display.show_waiting_count"] !== false
    readonly property bool show_estimate: s["display.show_estimated_wait"] === true
    readonly property bool waiting_line: (show_waiting || show_estimate) && tv.queues.count > 0
    readonly property var languages: s["display.languages"] && s["display.languages"].length ? s["display.languages"] : ["ar", "fr"]
    readonly property bool alternate: s["display.language_mode"] === "alternate"
    // Languages under each other in a row's service name: the row grows with them.
    readonly property int lines: per_service && !alternate ? languages.length : 1
    // With three languages the rows need more of the panel.
    readonly property real current_share: lines > 2 ? 0.36 : 0.42
    // Height of the zone below (or beside) the current call.
    readonly property real list_height: wide ? height : height * (1 - current_share)
    readonly property real list_width: wide ? width * 0.58 : width

    // Sizes below are in "units"; one unit is as large as lets the heading, every
    // row and the waiting tiles fit.
    readonly property int rows: Math.max(1, tv.calls.count)
    readonly property real row_units: Math.max(1.15, 0.12 + lines * 0.58)
    readonly property real row_gap: lines > 2 ? 0.12 : 0.2
    readonly property real name_units: lines > 1 ? 0.42 : 0.36
    readonly property real number_units: lines > 2 ? 1 : 0.75
    readonly property int tile_columns: Math.max(1, Math.min(4, tv.queues.count))
    readonly property int tile_rows: Math.ceil(tv.queues.count / tile_columns)
    readonly property real tile_units: show_estimate ? 1.6 : 1
    readonly property real waiting_units: waiting_line ? 0.9 + tile_rows * (tile_units + 0.2) : 0
    function unit_for(columns) {
        return Math.min(list_height / (1.5 + Math.ceil(rows / columns) * (row_units + row_gap) + waiting_units),
                        columns > 1 ? list_width / 18.5 : list_width / 12);
    }
    // Minutes in the first Latin language on the screen, in Arabic when there is none.
    readonly property string minutes_lang: {
        const shown = alternate ? [languages[((Window.window && Window.window.alt_index) || 0) % languages.length]] : languages;
        return shown.find(l => l !== "ar") || "ar";
    }
    // Tall rows in a low panel go side by side when that makes them clearly larger.
    readonly property int row_columns: lines > 1 && rows > 1 && unit_for(2) > unit_for(1) * 1.15 ? 2 : 1
    readonly property real unit: unit_for(row_columns)
    // Counter numbers on glass: the accent only where it is readable on the page.
    readonly property color number_ink: Look.number_color(theme.accent, Look.background_ends(theme), theme.text)

    CurrentCall {
        id: current
        objectName: "current_call"
        theme: root.theme
        x: 0
        y: 0
        width: root.wide ? root.width * 0.42 : root.width
        height: root.wide ? root.height : root.height * root.current_share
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
            texts: tv.texts["tv.recent_calls"]
            pixel_size: root.unit * 0.55
            weight: Font.DemiBold
            color: root.theme.text
        }

        Grid {
            columns: root.row_columns
            spacing: root.unit * root.row_gap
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
                    width: (list.width - (root.row_columns - 1) * root.unit * root.row_gap) / root.row_columns
                    height: root.unit * root.row_units
                    radius: root.unit * 0.25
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
                        objectName: "row_name"
                        visible: root.per_service
                        anchors { left: parent.left; leftMargin: root.unit * 0.6; verticalCenter: parent.verticalCenter }
                        width: parent.width * 0.4
                        alignment: Text.AlignLeft
                        texts: row_item.service_name
                        stacked: true
                        pixel_size: root.unit * root.name_units
                        color: row_item.ink
                    }
                    Text {
                        objectName: "row_number"
                        anchors { verticalCenter: parent.verticalCenter; horizontalCenter: parent.horizontalCenter
                                  horizontalCenterOffset: root.per_service ? parent.width * 0.08 : -parent.width * 0.15 }
                        text: row_item.has_call ? row_item.number : "—"
                        color: row_item.ink
                        font.family: tv.font_latin
                        font.pixelSize: root.unit * root.number_units
                        font.weight: Font.Bold
                    }
                    Text {
                        anchors { verticalCenter: parent.verticalCenter; right: parent.right; rightMargin: root.unit * 0.6 }
                        text: row_item.has_call ? "➜ " + row_item.counter_number : ""
                        color: row_item.is_current ? row_item.ink : root.number_ink
                        font.family: tv.font_latin
                        font.pixelSize: root.unit * root.number_units
                        font.weight: Font.Bold
                    }
                }
            }
        }
    }

    // People waiting, and the estimated time, per service.
    Column {
        id: waiting
        objectName: "waiting"
        visible: root.waiting_line
        anchors { left: list.left; right: parent.right; bottom: parent.bottom }
        spacing: root.unit * 0.1

        I18nLabel {
            objectName: "waiting_heading"
            width: waiting.width
            height: root.unit * 0.6
            texts: !root.show_waiting ? tv.texts["tv.estimated_time"]
                 : root.show_estimate ? S.join(tv.texts["tv.waiting"], tv.texts["tv.estimated_time"]) : tv.texts["tv.waiting"]
            pixel_size: root.unit * 0.4
            weight: Font.DemiBold
            color: root.theme.text
        }
        Grid {
            columns: root.tile_columns
            spacing: root.unit * 0.2
            Repeater {
                model: tv.queues
                delegate: Waiting_tile {
                    required property int index
                    objectName: "waiting_tile_" + index
                    required letter
                    required service_color
                    required waiting_count
                    required estimated_wait_min
                    theme: root.theme
                    unit: root.unit
                    width: (waiting.width - (root.tile_columns - 1) * root.unit * 0.2) / root.tile_columns
                    height: root.unit * root.tile_units
                    show_waiting: root.show_waiting
                    show_estimate: root.show_estimate
                    minutes: S.pick(tv.texts["tv.minutes"], root.minutes_lang)
                    minutes_font: S.is_rtl(root.minutes_lang) ? tv.font_arabic : tv.font_latin
                }
            }
        }
    }
}
