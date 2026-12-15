import QtQuick

// One service on the start page: a glass card edged in the service's colour
// (or the bank's accent), with its icon, its name in the customer's language
// and its waiting count / estimate. The colour never carries text.
Big_button {
    required property var modelData

    objectName: "service_" + modelData.code
    edge_color: modelData.color !== "" ? modelData.color : kiosk.theme.accent
    text: modelData.name
    sub_text: modelData.meta
    icon_url: modelData.icon_url
    icon_beside: kiosk.template_name !== "grid"
    onClicked: kiosk.choose_service(modelData.id)
}
