import QtQuick
import QtQuick.Layouts

// After the service, when the bank has priority categories: the first
// choice takes a normal ticket; "back" returns to the services.
Item {
    id: page

    readonly property real u: Math.min(width, height * 1.6) / 100

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 4 * page.u
        spacing: 2.5 * page.u

        Text {
            Layout.fillWidth: true
            text: kiosk.chosen_service_name
            color: kiosk.theme.text
            font.family: kiosk.font_family
            font.pixelSize: 5 * page.u
            font.bold: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }

        Repeater {
            model: kiosk.categories
            delegate: Big_button {
                required property var modelData
                required property int index
                objectName: index === 0 ? "priority_none" : "priority_" + modelData.id
                Layout.fillWidth: true
                // Lower buttons when there are many, so that "back" stays on the screen.
                Layout.fillHeight: true
                Layout.preferredHeight: 12 * page.u
                Layout.maximumHeight: 12 * page.u
                Layout.minimumHeight: 5 * page.u
                u: page.u
                primary: true
                font_px: 3.6 * page.u
                text: modelData.name
                onClicked: kiosk.choose_category(modelData.id)
            }
        }

        Item { Layout.fillHeight: true }

        Big_button {
            objectName: "back"
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: 30 * page.u
            Layout.preferredHeight: 9 * page.u
            u: page.u
            font_px: 3 * page.u
            text: kiosk.tx["kiosk.back"]
            onClicked: kiosk.back()
        }
    }
}
