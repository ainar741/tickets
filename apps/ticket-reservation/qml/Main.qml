import QtQuick

// The kiosk screen. Everything shown comes from the model `kiosk`
// (src/kiosk_model.h): page, texts in the customer's language, theme.
// No colour, font or text is written here.
Item {
    id: root
    width: 1280
    height: 800

    LayoutMirroring.enabled: kiosk.rtl
    LayoutMirroring.childrenInherit: true

    Rectangle {
        anchors.fill: parent
        color: kiosk.theme.background
    }

    // The bank's background image (brand.background), over its colour.
    Image {
        objectName: "background"
        anchors.fill: parent
        visible: kiosk.background_url !== ""
        source: kiosk.background_url
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
    }

    Loader {
        id: page_loader
        objectName: "page_loader"
        anchors.fill: parent
        sourceComponent: {
            switch (kiosk.page) {
            case "category": return category_page
            case "result": return result_page
            case "message": return message_page
            case "closed": return closed_page
            default: return start_page // start, and start under the working overlay
            }
        }
    }

    Working_overlay {
        anchors.fill: parent
        visible: kiosk.page === "working"
    }

    Component { id: start_page; Start_page {} }
    Component { id: category_page; Category_page {} }
    Component { id: result_page; Result_page {} }
    Component { id: message_page; Message_page {} }
    Component { id: closed_page; Closed_page {} }
}
