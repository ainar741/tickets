import QtQuick
import "Look.js" as Look

// A glass card (look-rendering §2): the bank's surface, translucent when
// theme.glass is on, a thin border in the text colour, a top highlight on dark
// backgrounds, an optional accent edge on the start side (mirrored in
// right-to-left), and a soft shadow or a glow where effects run.
Item {
    id: card

    property var theme: ({})
    property real radius: 18
    property real border_width: 1
    property color border_color: theme.text ? Look.glass_border(theme) : "transparent"
    property color edge_color: "transparent"
    property real edge_width: 0
    property bool shadow: true
    property bool glow: false
    property color glow_color: theme.accent || "transparent"
    property real glow_blur: 1.0
    readonly property bool effects: GraphicsInfo.api !== GraphicsInfo.Software && GraphicsInfo.api !== GraphicsInfo.Unknown
    default property alias content: inner.data

    Rectangle {
        id: body
        anchors.fill: parent
        radius: card.radius
        color: card.theme.surface ? Look.glass_fill(card.theme) : "transparent"
        border.width: card.border_width
        border.color: card.border_color

        layer.enabled: card.effects && (card.shadow || card.glow)
        layer.effect: Glow {
            glow_color: card.glow ? card.glow_color : Look.shadow_color(card.theme)
            glow_blur: card.glow ? card.glow_blur : 1.0
            lift: card.glow ? 0 : 6
        }
    }

    Rectangle {
        // top highlight
        x: card.radius
        y: 1
        width: Math.max(0, card.width - 2 * card.radius)
        height: 1
        color: card.theme.text_on_primary ? Look.glass_highlight(card.theme) : "transparent"
    }

    Rectangle {
        // accent edge, on the start side
        visible: card.edge_width > 0
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.topMargin: card.radius / 2
        anchors.bottomMargin: card.radius / 2
        anchors.leftMargin: card.border_width
        width: card.edge_width
        radius: card.edge_width / 2
        color: card.edge_color
    }

    Item {
        id: inner
        anchors.fill: parent
    }
}
