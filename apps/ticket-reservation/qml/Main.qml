import QtQuick
import BankQueue.Look

// The kiosk screen. Everything shown comes from the model `kiosk`
// (src/kiosk_model.h): page, texts in the customer's language, theme.
// No colour, font or text is written here.
Item {
    id: root
    width: 1280
    height: 800

    LayoutMirroring.enabled: kiosk.rtl
    LayoutMirroring.childrenInherit: true

    Gradient_fill {
        anchors.fill: parent
        mode: kiosk.theme.gradient
        angle: kiosk.theme.gradient_angle
        from_color: kiosk.theme.background
        to_color: kiosk.theme.background_end
    }

    // The bank's background image (brand.background), over its colours.
    Image {
        objectName: "background"
        anchors.fill: parent
        visible: kiosk.background_url !== ""
        source: kiosk.background_url
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
    }

    Offline_marker {
        id: offline_marker
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        u: Math.min(root.width, root.height * 1.6) / 100
    }

    Loader {
        id: page_loader
        objectName: "page_loader"
        anchors.top: offline_marker.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        sourceComponent: {
            switch (kiosk.page) {
            case "category": return category_page
            case "result": return result_page
            case "message": return message_page
            case "closed": return closed_page
            case "idle": return idle_page
            default: return start_page // start, and start under the working overlay
            }
        }
        // A new page fades in; it takes touches from the first moment.
        onLoaded: fade_in.restart()
        NumberAnimation on opacity {
            id: fade_in
            from: 0
            to: 1
            duration: 150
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
    Component { id: idle_page; Idle_page {} }
}
