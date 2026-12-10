import QtQuick

// One service on the start page: its colour (or the theme's primary), its
// name in the customer's language and its waiting count / estimate.
Big_button {
    required property var modelData

    objectName: "service_" + modelData.code
    color: modelData.color !== "" ? modelData.color : kiosk.theme.primary
    text_color: kiosk.theme.text_on_primary
    text: modelData.name
    sub_text: modelData.meta
    onClicked: kiosk.choose_service(modelData.id)
}
