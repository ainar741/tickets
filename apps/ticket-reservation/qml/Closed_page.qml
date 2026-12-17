import QtQuick
import BankQueue.Look

// The branch is closed: say so, and when it opens next, in the customer's
// language. No service.
Item {
    id: page

    readonly property real u: Math.min(width, height * 1.6) / 100

    Header_bar {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        u: page.u
    }

    Column {
        anchors.centerIn: parent
        width: parent.width - 10 * page.u
        spacing: 3 * page.u

        Language_bar {
            anchors.horizontalCenter: parent.horizontalCenter
            u: page.u
        }
        Glass_card {
            objectName: "closed_card"
            theme: kiosk.theme
            radius: 1.04 * page.u
            width: parent.width
            height: closed_texts.height + 8 * page.u

            Column {
                id: closed_texts
                anchors.centerIn: parent
                width: parent.width - 8 * page.u
                spacing: 3 * page.u

                Text {
                    width: parent.width
                    text: kiosk.closed_text
                    color: kiosk.theme.text
                    font.family: kiosk.font_family
                    font.pixelSize: 6 * page.u
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }
                Text {
                    width: parent.width
                    visible: text !== ""
                    text: kiosk.opens_at_text
                    color: kiosk.theme.text
                    font.family: kiosk.font_family
                    font.pixelSize: 4 * page.u
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }
            }
        }
    }
}
