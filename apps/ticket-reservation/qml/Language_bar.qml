import QtQuick

// One button per language the bank offers, in its order, each labelled in
// its own language; the current one stands out. Hidden with one language.
Row {
    id: bar

    property real u: 8

    visible: kiosk.languages.length > 0
    spacing: 2 * u

    Repeater {
        model: kiosk.languages
        delegate: Big_button {
            required property var modelData
            readonly property bool current: modelData.code === kiosk.lang
            objectName: "lang_" + modelData.code
            width: 18 * bar.u
            height: 7 * bar.u
            color: current ? kiosk.theme.accent : kiosk.theme.surface
            text_color: current ? kiosk.theme.text_on_accent : kiosk.theme.text
            font_px: 2.6 * bar.u
            text: modelData.label
            onClicked: kiosk.choose_language(modelData.code)
        }
    }
}
