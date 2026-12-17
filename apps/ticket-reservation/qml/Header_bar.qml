import QtQuick
import BankQueue.Look

// The bank's bar: its logo and name on its primary surface, as in the admin
// preview. Hidden when the bank has neither.
Item {
    id: bar

    property real u: 8

    visible: kiosk.logo_url !== "" || kiosk.brand_name !== ""
    height: visible ? 11 * u : 0

    Gradient_fill {
        anchors.fill: parent
        mode: kiosk.theme.gradient
        angle: kiosk.theme.gradient_angle
        from_color: kiosk.theme.primary
        to_color: kiosk.theme.primary_end
    }

    Row {
        anchors.verticalCenter: parent.verticalCenter
        anchors.horizontalCenter: parent.horizontalCenter
        spacing: 2 * bar.u

        Image {
            objectName: "logo"
            anchors.verticalCenter: parent.verticalCenter
            visible: kiosk.logo_url !== ""
            source: kiosk.logo_url
            height: 8 * bar.u
            sourceSize.height: Math.ceil(height) // an SVG is drawn at the size it is shown
            width: Math.min(implicitWidth * height / Math.max(1, implicitHeight), 40 * bar.u)
            fillMode: Image.PreserveAspectFit
            asynchronous: true
        }
        Text {
            objectName: "brand_name"
            anchors.verticalCenter: parent.verticalCenter
            visible: text !== ""
            text: kiosk.brand_name
            color: kiosk.theme.text_on_primary
            font.family: kiosk.font_family
            font.pixelSize: 4 * bar.u
            font.bold: true
        }
    }
}
