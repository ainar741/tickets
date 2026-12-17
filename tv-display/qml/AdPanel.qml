import QtQuick
import QtMultimedia
import BankQueue.Look
import "Strings.js" as S

// The ad area. Plays only from the local cache (tv.ad.source is a file URL).
// Images advance on the scheduler's timer; videos report their end. While a
// call is announced, ad sound drops to announcement.duck_ads_percent. The area
// is a glass card; with nothing to play it shows the bank's logo and branch.
Glass_card {
    id: root

    readonly property var ad: tv.ad
    readonly property bool has_ad: ad !== undefined && ad.source !== undefined
    readonly property bool is_video: has_ad && ad.kind === "video"
    readonly property real duck: (tv.settings["announcement.duck_ads_percent"] !== undefined
                                  ? tv.settings["announcement.duck_ads_percent"] : 20) / 100

    shadow: false
    clip: true

    onAdChanged: {
        if (is_video) {
            player.stop();
            player.source = ad.source;
            player.play();
        } else {
            player.stop();
            player.source = "";
        }
    }

    Image {
        anchors.fill: parent
        visible: root.has_ad && !root.is_video
        source: visible ? root.ad.source : ""
        fillMode: Image.PreserveAspectFit
        asynchronous: true
        cache: false
    }

    MediaPlayer {
        id: player
        videoOutput: video
        audioOutput: AudioOutput {
            volume: tv.announcing ? root.duck : 1.0
            Behavior on volume { NumberAnimation { duration: 300 } }
        }
        onMediaStatusChanged: {
            if (mediaStatus === MediaPlayer.EndOfMedia && root.has_ad)
                tv.ad_ended(root.ad.seq);
        }
        onErrorOccurred: (error, errorString) => {
            console.warn("ad video error:", errorString);
            if (root.has_ad)
                tv.ad_ended(root.ad.seq);
        }
    }

    VideoOutput {
        id: video
        anchors.fill: parent
        visible: root.is_video
        fillMode: VideoOutput.PreserveAspectFit
    }

    // Nothing to play (no playlist, out of schedule, still downloading).
    Column {
        anchors.centerIn: parent
        width: parent.width * 0.8
        visible: !root.has_ad
        spacing: root.height * 0.03
        Image {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: source != ""
            source: tv.logo_url
            height: root.height * 0.22
            width: parent.width
            fillMode: Image.PreserveAspectFit
            asynchronous: true
        }
        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: tv.logo_url == ""
            width: root.height * 0.08; height: width; radius: width / 2
            color: root.theme.accent || "transparent"
        }
        I18nLabel {
            width: parent.width
            texts: tv.branch_name
            stacked: true
            color: root.theme.text || "transparent"
            pixel_size: Math.min(root.height, root.width) * 0.07
            weight: Font.DemiBold
        }
    }
}
