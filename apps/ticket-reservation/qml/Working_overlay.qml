import QtQuick
import BankQueue.Look

// While a ticket is being issued: dims the screen and takes every touch,
// so one tap gives at most one ticket.
Item {
    id: overlay

    readonly property real u: Math.min(width, height * 1.6) / 100

    Rectangle {
        anchors.fill: parent
        color: kiosk.theme.background
        opacity: 0.6
    }

    MouseArea {
        anchors.fill: parent
        enabled: overlay.visible
    }

    Glass_card {
        anchors.centerIn: parent
        width: 22 * overlay.u
        height: width
        radius: 1.04 * overlay.u
        theme: kiosk.theme
    }

    Rectangle {
        id: spinner
        anchors.centerIn: parent
        width: 12 * overlay.u
        height: width
        radius: width / 2
        color: "transparent"
        border.width: width * 0.12
        border.color: kiosk.theme.accent

        Rectangle {
            width: spinner.border.width * 1.6
            height: width
            radius: width / 2
            color: kiosk.theme.text
            x: spinner.width / 2 - width / 2
            y: -width * 0.2
        }

        RotationAnimation on rotation {
            running: overlay.visible
            from: 0
            to: 360
            duration: 1000
            loops: Animation.Infinite
        }
    }
}
