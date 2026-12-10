import QtQuick

// The server cannot be reached: a thin strip across the top, in the theme's
// danger colour. The page moves down below it (Main.qml) and keeps showing
// the last known state. The text takes text_on_primary, the bank's colour
// for text on a strong background: theme.text is for the page and would be
// dark on red with a light theme. (The contract has no text_on_danger.)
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
        color: kiosk.theme.text_on_primary
        font.family: kiosk.font_family
        font.pixelSize: 2.4 * marker.u
        font.bold: true
        horizontalAlignment: Text.AlignHCenter
        elide: Text.ElideRight
    }
}
