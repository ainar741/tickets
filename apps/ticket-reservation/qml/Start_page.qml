import QtQuick
import QtQuick.Layouts

// The bank's bar, welcome, and the services in the bank's template
// (kiosk.template): grid (2 columns, 3 above 6 services), list, or large
// buttons; the language choice below them, as in the admin preview. More
// services than fit: the list scrolls, none is hidden.
Item {
    id: page

    readonly property real u: Math.min(width, height * 1.6) / 100
    readonly property int count: kiosk.services.length
    readonly property string tpl: kiosk.template_name
    readonly property int columns: tpl === "grid" ? (count > 6 ? 3 : 2) : 1
    readonly property int rows: Math.max(1, Math.ceil(count / columns))
    readonly property real gap: 2 * u
    readonly property real glow_room: u // around the buttons: the scrolling area clips their glow
    readonly property real max_button: tpl === "largeButtons" ? 30 * u : (tpl === "list" ? 13 * u : 20 * u)
    readonly property real button_height: Math.max(96, Math.min(max_button, (services_area.height - 2 * glow_room - gap * (rows - 1)) / rows))

    Header_bar {
        id: header
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        u: page.u
    }

    ColumnLayout {
        anchors.top: header.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 3 * page.u
        spacing: 2 * page.u

        Text {
            Layout.fillWidth: true
            visible: text !== ""
            text: kiosk.welcome_text
            color: kiosk.theme.text
            font.family: kiosk.font_family
            font.pixelSize: 5 * page.u
            font.bold: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }

        Text {
            Layout.fillWidth: true
            text: page.count > 0 ? kiosk.tx["kiosk.choose_service"] : kiosk.tx["kiosk.service_unavailable"]
            color: kiosk.theme.text
            font.family: kiosk.font_family
            font.pixelSize: 3.5 * page.u
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }

        Flickable {
            id: services_area
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            contentHeight: grid.height + 2 * page.glow_room
            boundsBehavior: Flickable.StopAtBounds

            GridLayout {
                id: grid
                x: page.glow_room
                y: page.glow_room
                width: services_area.width - 2 * page.glow_room
                columns: page.columns
                rowSpacing: page.gap
                columnSpacing: page.gap

                Repeater {
                    model: kiosk.services
                    delegate: Service_button {
                        Layout.fillWidth: true
                        Layout.preferredHeight: page.button_height
                        u: page.u
                        font_px: Math.min(page.button_height * 0.22, (page.tpl === "largeButtons" ? 5 : 3.6) * page.u)
                    }
                }
            }
        }

        Language_bar {
            Layout.alignment: Qt.AlignHCenter
            u: page.u
        }
    }
}
