import QtQuick

// The server cannot be reached: a thin strip across the top, in the theme's
// danger colour with its text_on_danger. The page moves down below it
// (Main.qml) and keeps showing the last known state.
Rectangle {
    id: marker

    property real u: 8

    objectName: "offline_marker"
    visible: !kiosk.online
    height: visible ? label.implicitHeight + 1.4 * u : 0
    color: kiosk.theme.danger

    Text {
        id: label
        objectName: "offline_label"
        anchors.centerIn: parent
        width: parent.width - 4 * marker.u
        text: kiosk.tx["kiosk.offline"]
        color: kiosk.theme.text_on_danger
        font.family: kiosk.font_family
        font.pixelSize: 2.4 * marker.u
        font.bold: true
        horizontalAlignment: Text.AlignHCenter
        elide: Text.ElideRight
    }
}
