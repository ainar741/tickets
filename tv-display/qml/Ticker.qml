import QtQuick
import BankQueue.Look
import "Strings.js" as S

// Scrolling band with display.ticker_text, in the screen languages, on glass
// with an accent edge. Hidden when every text is empty.
Glass_card {
    id: root

    readonly property var s: tv.settings
    readonly property var texts: s["display.ticker_text"] || ({})
    readonly property var languages: s["display.languages"] && s["display.languages"].length ? s["display.languages"] : ["ar", "fr"]
    readonly property bool eastern: s["display.digits"] === "eastern"
    readonly property string message: {
        let parts = [];
        for (let i = 0; i < languages.length; ++i) {
            const t = texts[languages[i]];
            if (t)
                parts.push(S.digits(t, languages[i], eastern));
        }
        return parts.join("     •     ");
    }
    readonly property bool has_text: message.length > 0
    // One line mixes the languages: the Arabic family also covers Latin text.
    readonly property bool has_arabic: languages.indexOf("ar") >= 0 && !!texts["ar"]

    radius: height * 0.3
    border_width: 2
    shadow: false
    edge_color: theme.accent || "transparent"
    edge_width: height * 0.1

    Item {
        anchors.fill: parent
        anchors.leftMargin: root.edge_width * 2
        anchors.rightMargin: root.radius / 2
        clip: true

        Text {
            id: label
            objectName: "ticker_text"
            anchors.verticalCenter: parent.verticalCenter
            text: root.message
            color: root.theme.text
            font.family: root.has_arabic ? tv.font_arabic : tv.font_latin
            font.pixelSize: root.height * 0.5
            font.weight: Font.DemiBold

            NumberAnimation on x {
                running: root.has_text && root.visible && label.implicitWidth > 0
                from: root.width
                to: -label.implicitWidth
                duration: Math.max(8000, (root.width + label.implicitWidth) / 0.12) // ~120 px/s
                loops: Animation.Infinite
            }
        }
    }
}
