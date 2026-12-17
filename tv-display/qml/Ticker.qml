import QtQuick
import BankQueue.Look
import "Strings.js" as S

// Scrolling band on glass with an accent edge: display.ticker_text in the screen
// languages, then the bank's exchange rates. Hidden when there is neither.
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
    readonly property var rates: tv.exchange_rates
    readonly property bool has_content: has_text || rates.length > 0
    readonly property bool arabic_only: languages.every(l => l === "ar")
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

        Row {
            id: band
            objectName: "ticker_band"
            height: parent.height
            spacing: root.height * 2   // clearly wider than the gaps inside a currency

            Text {
                objectName: "ticker_text"
                anchors.verticalCenter: parent.verticalCenter
                visible: root.has_text
                text: root.message
                color: root.theme.text
                font.family: root.has_arabic ? tv.font_arabic : tv.font_latin
                font.pixelSize: root.height * 0.5
                font.weight: Font.DemiBold
            }
            Repeater {
                model: root.rates
                Ticker_rate {
                    required property int index
                    required property var modelData
                    objectName: "ticker_rate_" + index
                    anchors.verticalCenter: parent.verticalCenter
                    rate: modelData
                    theme: root.theme
                    size: root.height * 0.46
                    eastern: root.eastern && root.arabic_only
                }
            }
        }

        // One pass from right to left, ~120 px/s. A new width (other text, other rates, the
        // first layout) starts a new pass: a running one keeps its old ends and duration.
        NumberAnimation {
            id: scroll
            target: band
            property: "x"
            from: root.width
            to: -band.width
            duration: Math.max(8000, (root.width + band.width) / 0.12)
            loops: Animation.Infinite
        }
        Timer {
            id: start_scroll
            interval: 0
            onTriggered: scroll.restart()
        }
        Connections {
            target: root
            function onWidthChanged() { start_scroll.restart(); }
            function onHas_contentChanged() { start_scroll.restart(); }
        }
        Connections {
            target: band
            function onWidthChanged() { start_scroll.restart(); }
        }
        Component.onCompleted: start_scroll.restart()
    }
}
