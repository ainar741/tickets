import QtQuick
import "Strings.js" as S

// One currency of the ticker: its image, its code and the bank's two
// prices, each behind an icon: no words, so nothing to translate.
Row {
    id: root

    required property var rate              // { currency, unit, buy, sell, image }
    property var theme: ({})
    property real size: 32                  // height of the figures
    property bool eastern: false            // eastern digits: an all-Arabic screen asks for them

    spacing: size * 0.45

    Image {
        objectName: "rate_image"
        anchors.verticalCenter: parent.verticalCenter
        visible: source != "" && status !== Image.Error
        source: root.rate.image
        height: root.size * 1.1
        width: height * 1.5
        sourceSize.height: Math.ceil(height)
        fillMode: Image.PreserveAspectFit
        mipmap: true
        asynchronous: true
    }
    Text {
        objectName: "rate_currency"
        anchors.verticalCenter: parent.verticalCenter
        text: (root.rate.unit > 1 ? S.digits(root.rate.unit, "ar", root.eastern) + " " : "") + root.rate.currency
        color: root.theme.text
        font.family: tv.font_latin
        font.pixelSize: root.size
        font.weight: Font.Bold
    }
    Repeater {
        model: [{ kind: "buy", value: root.rate.buy }, { kind: "sell", value: root.rate.sell }]
        Row {
            required property var modelData
            required property int index
            anchors.verticalCenter: parent.verticalCenter
            spacing: root.size * 0.25
            leftPadding: root.size * (index === 0 ? 0.15 : 0.35)
            Tv_icon {
                objectName: parent.modelData.kind + "_icon"
                anchors.verticalCenter: parent.verticalCenter
                kind: parent.modelData.kind
                size: root.size * 0.8
                color: root.theme.text
            }
            Text {
                objectName: "rate_" + parent.modelData.kind
                anchors.verticalCenter: parent.verticalCenter
                text: S.digits(S.price(parent.modelData.value), "ar", root.eastern)
                color: root.theme.text
                font.family: root.eastern ? tv.font_arabic : tv.font_latin
                font.pixelSize: root.size
                font.weight: Font.DemiBold
            }
        }
    }
}
