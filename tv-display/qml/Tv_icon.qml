import QtQuick

// A small drawn icon: "people" or "clock" (waiting tiles), "buy" or "sell" (exchange rates: an
// arrow into the bank's tray, or out of it; a bare arrow would read as a rate going up or down).
// A Canvas, not a Shape: on the software renderer a Shape ignores the ticker's clipping.
Canvas {
    id: root

    property string kind: "people"
    property color color: "white"
    property real size: 24
    // On a 24×24 grid. Filled, or drawn with a round line of this width.
    readonly property real line: kind === "people" ? 0 : 2.6
    readonly property string shape: ({
        people: "M12 11.5a4.5 4.5 0 1 0 0-9a4.5 4.5 0 0 0 0 9z M3 21.5c0-4.6 4-7.5 9-7.5s9 2.9 9 7.5z",
        clock: "M12 2.5a9.5 9.5 0 1 0 0 19a9.5 9.5 0 0 0 0-19z M12 7v5.5h4.5",
        buy: "M3 14v7h18v-7 M12 2.5v13 M6.8 10.3l5.2 5.2l5.2-5.2",
        sell: "M3 14v7h18v-7 M12 15.5v-13 M6.8 7.7l5.2-5.2l5.2 5.2"
    })[kind] || ""

    implicitWidth: size
    implicitHeight: size
    width: Math.round(size)
    height: Math.round(size)

    onShapeChanged: requestPaint()
    onColorChanged: requestPaint()
    onPaint: {
        const ctx = getContext("2d");
        ctx.reset();
        ctx.scale(width / 24, height / 24);
        ctx.path = shape;
        if (line > 0) {
            ctx.lineWidth = line;
            ctx.lineCap = "round";
            ctx.lineJoin = "round";
            ctx.strokeStyle = color;
            ctx.stroke();
        } else {
            ctx.fillStyle = color;
            ctx.fill();
        }
    }
}
