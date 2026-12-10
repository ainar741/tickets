import QtQuick
import BankQueue.Look
import "Strings.js" as S

// The call being announced: ticket number → counter. At rest, the card is the
// bank's primary surface (with its gradient); while a call is highlighted
// (display.call_highlight_sec) it turns to the accent colour, pulses and glows.
// Text colours follow look-rendering §3; motion follows §6.
Item {
    id: root

    property var theme: ({})
    readonly property var call: tv.current_call
    readonly property bool has_call: call && call.number !== undefined && call.number !== ""
    readonly property bool lit: tv.highlight && has_call
    readonly property bool effects: GraphicsInfo.api !== GraphicsInfo.Software && GraphicsInfo.api !== GraphicsInfo.Unknown
    readonly property real radius: Math.min(height, width) * 0.06

    // Text on the card: on the accent while lit, on the primary surface otherwise.
    readonly property color ink: lit ? theme.text_on_accent : theme.text_on_primary
    // The big number keeps the accent only where it stays readable on the primary surface.
    readonly property color number_ink: lit ? theme.text_on_accent
                                            : Look.number_color(theme.accent, Look.primary_ends(theme), theme.text_on_primary)
    property real pulse: 0.6

    SequentialAnimation on scale {
        running: root.lit
        loops: Animation.Infinite
        alwaysRunToEnd: true
        NumberAnimation { to: 1.03; duration: 450; easing.type: Easing.InOutQuad }
        NumberAnimation { to: 1.0; duration: 450; easing.type: Easing.InOutQuad }
    }
    SequentialAnimation on pulse {
        running: root.lit && root.effects
        loops: Animation.Infinite
        NumberAnimation { to: 1.0; duration: 450; easing.type: Easing.InOutQuad }
        NumberAnimation { to: 0.6; duration: 450; easing.type: Easing.InOutQuad }
    }

    Item {
        id: card
        anchors.fill: parent
        layer.enabled: root.effects
        layer.effect: Glow {
            glow_color: root.lit ? root.theme.accent : Look.shadow_color(root.theme)
            glow_blur: root.lit ? root.pulse : 1.0
            lift: root.lit ? 0 : 6
        }

        Gradient_fill {
            objectName: "call_fill"
            anchors.fill: parent
            radius: root.radius
            mode: root.lit ? "none" : root.theme.gradient
            angle: root.theme.gradient_angle
            from_color: root.lit ? root.theme.accent : root.theme.primary
            to_color: root.lit ? root.theme.accent : root.theme.primary_end
        }
    }

    I18nLabel {
        id: title
        objectName: "now_serving"
        anchors { top: parent.top; left: parent.left; right: parent.right; topMargin: root.height * 0.05 }
        height: root.height * 0.14
        texts: S.labels.now_serving
        color: root.ink
        weight: Font.DemiBold
        pixel_size: Math.min(root.height * 0.09, root.width * 0.045)
    }

    Row {
        anchors.centerIn: parent
        anchors.verticalCenterOffset: root.height * 0.05
        spacing: root.width * 0.03
        visible: root.has_call

        // Ticket numbers are always shown as printed, to match the paper ticket.
        Text {
            objectName: "call_number"
            anchors.verticalCenter: parent.verticalCenter
            text: root.has_call ? root.call.number : ""
            color: root.number_ink
            font.family: tv.font_latin
            font.pixelSize: Math.min(root.height * 0.42, root.width * 0.15)
            font.weight: Font.Black
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: "➜"
            color: root.ink
            font.pixelSize: Math.min(root.height * 0.25, root.width * 0.07)
        }
        Column {
            anchors.verticalCenter: parent.verticalCenter
            I18nLabel {
                anchors.horizontalCenter: parent.horizontalCenter
                texts: S.labels.counter
                stacked: true
                width: root.width * 0.22
                color: root.ink
                pixel_size: Math.min(root.height * 0.08, root.width * 0.04)
            }
            Text {
                objectName: "call_counter"
                anchors.horizontalCenter: parent.horizontalCenter
                text: root.has_call ? root.call.counter_number : ""
                color: root.number_ink
                font.family: tv.font_latin
                font.pixelSize: Math.min(root.height * 0.36, root.width * 0.13)
                font.weight: Font.Black
            }
        }
    }

    Text {
        anchors.centerIn: parent
        visible: !root.has_call
        text: "—"
        color: root.ink
        opacity: 0.5
        font.pixelSize: root.height * 0.3
    }
}
