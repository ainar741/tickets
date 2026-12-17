import QtQuick
import QtQuick.Shapes

// A rectangle filled the bank's way (look-rendering §1): a solid colour, or a
// linear (CSS angle) or radial gradient from from_color to to_color.
Item {
    id: root

    property string mode: "none" // theme.gradient
    property int angle: 0 // theme.gradient_angle
    property color from_color: "transparent"
    property color to_color: from_color
    property real radius: 0

    readonly property var points: {
        const a = angle * Math.PI / 180;
        const dx = Math.sin(a), dy = -Math.cos(a);
        const half = (Math.abs(width * dx) + Math.abs(height * dy)) / 2;
        return { x1: width / 2 - dx * half, y1: height / 2 - dy * half, x2: width / 2 + dx * half, y2: height / 2 + dy * half };
    }

    Rectangle {
        anchors.fill: parent
        visible: root.mode !== "linear" && root.mode !== "radial"
        radius: root.radius
        color: root.from_color
    }

    Shape {
        anchors.fill: parent
        visible: root.mode === "linear" || root.mode === "radial"
        antialiasing: true

        ShapePath {
            strokeWidth: -1
            strokeColor: "transparent"
            fillGradient: root.mode === "radial" ? radial : linear

            PathRectangle {
                x: 0
                y: 0
                width: root.width
                height: root.height
                radius: root.radius
            }
        }
    }

    LinearGradient {
        id: linear
        x1: root.points.x1
        y1: root.points.y1
        x2: root.points.x2
        y2: root.points.y2
        GradientStop { position: 0; color: root.from_color }
        GradientStop { position: 1; color: root.to_color }
    }

    RadialGradient {
        id: radial
        centerX: root.width / 2
        centerY: root.height / 2
        centerRadius: Math.sqrt(root.width * root.width + root.height * root.height) / 2
        focalX: centerX
        focalY: centerY
        GradientStop { position: 0; color: root.from_color }
        GradientStop { position: 1; color: root.to_color }
    }
}
