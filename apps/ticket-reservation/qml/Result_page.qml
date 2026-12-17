import QtQuick
import QtQuick.Layouts
import BankQueue.Look

// The issued ticket on a glass card: the number in large type, the service,
// people ahead and estimate. Below it, on the page, the print result. Back to
// the start after 8 s (20 s when printing failed: the customer must note the
// number), or on "OK".
Item {
    id: page

    readonly property real u: Math.min(width, height * 1.6) / 100
    readonly property bool failed: kiosk.print_state === "failed"
    // What lies behind the number: the card over each end of the page's gradient.
    readonly property var card_colors: Look.background_ends(kiosk.theme).map(
        bg => Look.over(Look.glass_fill(kiosk.theme), bg))

    component Line: Text {
        Layout.fillWidth: true
        color: kiosk.theme.text
        font.family: kiosk.font_family
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
    }

    ColumnLayout {
        anchors.centerIn: parent
        width: parent.width - 8 * page.u
        spacing: 0.8 * page.u

        Glass_card {
            objectName: "result_card"
            Layout.fillWidth: true
            Layout.preferredHeight: ticket.implicitHeight + 2 * page.u
            theme: kiosk.theme
            radius: 1.04 * page.u

            ColumnLayout {
                id: ticket
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.margins: 2 * page.u
                spacing: 0

                Line {
                    text: kiosk.tx["kiosk.your_number"]
                    font.pixelSize: 3.8 * page.u
                }
                Item {
                    // Digits and capitals only: less room than the font's full line.
                    Layout.fillWidth: true
                    Layout.preferredHeight: 17.5 * page.u

                    Text {
                        objectName: "ticket_number"
                        anchors.centerIn: parent
                        text: kiosk.ticket_number
                        color: Look.number_color(kiosk.theme.accent, page.card_colors, kiosk.theme.text)
                        font.family: kiosk.font_family
                        font.pixelSize: 22 * page.u
                        font.bold: true
                    }
                }
                Line {
                    text: kiosk.ticket_service
                    font.pixelSize: 4 * page.u
                }
                Line {
                    visible: text !== ""
                    text: kiosk.ticket_meta
                    font.pixelSize: 3 * page.u
                }
            }
        }
        Line {
            objectName: "print_status"
            text: page.failed ? kiosk.tx["kiosk.printer_error"]
                : kiosk.print_state === "printed" ? kiosk.tx["kiosk.take_ticket"] : kiosk.tx["kiosk.printing"]
            color: page.failed ? kiosk.theme.danger : kiosk.theme.text
            font.pixelSize: 3.6 * page.u
            font.bold: true
        }
        Line {
            visible: page.failed
            text: kiosk.tx["kiosk.note_number"]
            font.pixelSize: 3.2 * page.u
        }
        Big_button {
            objectName: "ok"
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: 26 * page.u
            Layout.preferredHeight: 8 * page.u
            visible: kiosk.print_state !== "printing"
            u: page.u
            primary: true
            font_px: 3.4 * page.u
            text: kiosk.tx["kiosk.ok"]
            onClicked: kiosk.ok()
        }
    }
}
