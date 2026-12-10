import QtQuick
import "Strings.js" as S

// Shown while the server is unreachable. The last known state stays on screen.
Row {
    id: root
    property real size: 24
    property var theme: ({})
    spacing: size * 0.4
    visible: !tv.online

    Rectangle {
        anchors.verticalCenter: parent.verticalCenter
        width: root.size; height: width; radius: width / 2
        color: root.theme.danger || "transparent"
        SequentialAnimation on opacity {
            running: root.visible
            loops: Animation.Infinite
            NumberAnimation { to: 0.3; duration: 800 }
            NumberAnimation { to: 1.0; duration: 800 }
        }
    }
    I18nLabel {
        anchors.verticalCenter: parent.verticalCenter
        texts: S.labels.offline
        color: root.theme.text || "transparent"
        pixel_size: root.size * 0.8
    }
}
