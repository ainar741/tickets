import QtQuick
import QtQuick.Shapes

// A small drawn icon for the waiting tiles: "people" or "clock".
Item {
    id: root

    property string kind: "people"
    property color color: "white"
    property real size: 24
    readonly property real stroke: Math.max(1, size * 0.1)

    implicitWidth: size
    implicitHeight: size

    Shape {
        visible: root.kind === "people"
        width: 24
        height: 24
        transformOrigin: Item.TopLeft
        scale: root.size / 24
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeWidth: -1
            fillColor: root.color
            PathSvg { path: "M12 11.5a4.5 4.5 0 1 0 0-9a4.5 4.5 0 0 0 0 9z M3 21.5c0-4.6 4-7.5 9-7.5s9 2.9 9 7.5z" }
        }
    }

    Rectangle { // clock face, with its two hands
        visible: root.kind === "clock"
        width: Math.round(root.size)
        height: width
        antialiasing: true
        radius: width / 2
        color: "transparent"
        border.width: root.stroke
        border.color: root.color
        Rectangle {
            x: (parent.width - width) / 2
            y: root.size * 0.22
            width: root.stroke
            height: root.size * 0.33
            color: root.color
        }
        Rectangle {
            x: (parent.width - root.stroke) / 2
            y: root.size * 0.55 - height
            width: root.size * 0.28
            height: root.stroke
            color: root.color
        }
    }
}
