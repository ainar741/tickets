import QtQuick
import QtQuick.Layouts

// Welcome, language choice, and the services in the bank's template
// (kiosk.template): grid (2 columns, 3 above 6 services), list, or large
// buttons. More services than fit: the list scrolls, none is hidden.
Item {
    id: page

    readonly property real u: Math.min(width, height * 1.6) / 100
    readonly property int count: kiosk.services.length
    readonly property string tpl: kiosk.template_name
    readonly property int columns: tpl === "grid" ? (count > 6 ? 3 : 2) : 1
    readonly property int rows: Math.max(1, Math.ceil(count / columns))
    readonly property real gap: 2 * u
    readonly property real max_button: tpl === "largeButtons" ? 30 * u : (tpl === "list" ? 13 * u : 20 * u)
    readonly property real button_height: Math.max(96, Math.min(max_button, (services_area.height - gap * (rows - 1)) / rows))

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 3 * page.u
        spacing: 2 * page.u

        Text {
            Layout.fillWidth: true
            visible: text !== ""
            text: kiosk.welcome_text
            color: kiosk.theme.text
            font.pixelSize: 5 * page.u
            font.bold: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }

        Row {
            Layout.alignment: Qt.AlignHCenter
            visible: kiosk.languages.length > 0
            spacing: 2 * page.u
            Repeater {
                model: kiosk.languages
                delegate: Big_button {
                    required property var modelData
                    objectName: "lang_" + modelData.code
                    width: 18 * page.u
                    height: 7 * page.u
                    color: modelData.code === kiosk.lang ? kiosk.theme.accent : kiosk.theme.surface
                    text_color: modelData.code === kiosk.lang ? kiosk.theme.text_on_accent : kiosk.theme.text
                    font_px: 2.6 * page.u
                    text: modelData.label
                    onClicked: kiosk.choose_language(modelData.code)
                }
            }
        }

        Text {
            Layout.fillWidth: true
            text: page.count > 0 ? kiosk.tx["kiosk.choose_service"] : kiosk.tx["kiosk.service_unavailable"]
            color: kiosk.theme.text
            font.pixelSize: 3.5 * page.u
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }

        Flickable {
            id: services_area
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            contentHeight: grid.height
            boundsBehavior: Flickable.StopAtBounds

            GridLayout {
                id: grid
                width: services_area.width
                columns: page.columns
                rowSpacing: page.gap
                columnSpacing: page.gap

                Repeater {
                    model: kiosk.services
                    delegate: Service_button {
                        Layout.fillWidth: true
                        Layout.preferredHeight: page.button_height
                        font_px: Math.min(page.button_height * 0.22, (page.tpl === "largeButtons" ? 5 : 3.6) * page.u)
                    }
                }
            }
        }
    }
}
