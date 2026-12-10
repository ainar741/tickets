import QtQuick
import QtQuick.Layouts

// The issued ticket: the number in large type, the service, people ahead
// and estimate, then the print result. Back to the start after 8 s (20 s
// when printing failed: the customer must note the number), or on "OK".
Item {
    id: page

    readonly property real u: Math.min(width, height * 1.6) / 100
    readonly property bool failed: kiosk.print_state === "failed"

    ColumnLayout {
        anchors.centerIn: parent
        width: parent.width - 8 * page.u
        spacing: 2 * page.u

        Text {
            Layout.fillWidth: true
            text: kiosk.tx["kiosk.your_number"]
            color: kiosk.theme.text
            font.family: kiosk.font_family
            font.pixelSize: 4.5 * page.u
            horizontalAlignment: Text.AlignHCenter
        }
        Text {
            objectName: "ticket_number"
            Layout.fillWidth: true
            text: kiosk.ticket_number
            color: kiosk.theme.accent
            font.family: kiosk.font_family
            font.pixelSize: 22 * page.u
            font.bold: true
            horizontalAlignment: Text.AlignHCenter
        }
        Text {
            Layout.fillWidth: true
            text: kiosk.ticket_service
            color: kiosk.theme.text
            font.family: kiosk.font_family
            font.pixelSize: 4 * page.u
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }
        Text {
            Layout.fillWidth: true
            visible: text !== ""
            text: kiosk.ticket_meta
            color: kiosk.theme.text
            font.family: kiosk.font_family
            font.pixelSize: 3 * page.u
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }
        Text {
            objectName: "print_status"
            Layout.fillWidth: true
            Layout.topMargin: 2 * page.u
            text: page.failed ? kiosk.tx["kiosk.printer_error"]
                : kiosk.print_state === "printed" ? kiosk.tx["kiosk.take_ticket"] : kiosk.tx["kiosk.printing"]
            color: page.failed ? kiosk.theme.danger : kiosk.theme.text
            font.family: kiosk.font_family
            font.pixelSize: 3.6 * page.u
            font.bold: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }
        Text {
            Layout.fillWidth: true
            visible: page.failed
            text: kiosk.tx["kiosk.note_number"]
            color: kiosk.theme.text
            font.family: kiosk.font_family
            font.pixelSize: 3.6 * page.u
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }
        Big_button {
            objectName: "ok"
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 2 * page.u
            Layout.preferredWidth: 26 * page.u
            Layout.preferredHeight: 9 * page.u
            visible: kiosk.print_state !== "printing"
            color: kiosk.theme.accent
            text_color: kiosk.theme.text_on_accent
            font_px: 3.4 * page.u
            text: kiosk.tx["kiosk.ok"]
            onClicked: kiosk.ok()
        }
    }
}
