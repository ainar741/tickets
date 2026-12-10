import QtQuick
import QtQuick.Effects

// Soft shadow or glow for an item's layer (look-rendering §2 and §6):
//   layer.enabled: Glow.runs(item) ... ; layer.effect: Glow { glow_color: ... }
// Only where shader effects run: the software renderer (offscreen tests, no
// GPU) shows the item without it.
MultiEffect {
    property color glow_color: "transparent"
    property real glow_blur: 1.0
    property real lift: 6

    shadowEnabled: true
    shadowColor: glow_color
    shadowBlur: glow_blur
    blurMax: 32
    shadowHorizontalOffset: 0
    shadowVerticalOffset: lift
    autoPaddingEnabled: true
}
