import QtQuick
import SAMO 1.0

Item {
    id: root
    property real _angle: 0
    readonly property bool _spinning: status === "active" || status === "waiting"
    property bool reducedMotion: false
    property string status: "idle"

    implicitHeight: Theme.px(24)
    implicitWidth: Theme.px(24)

    onStatusChanged: drawing.requestPaint()

    Canvas {
        id: drawing
        anchors.fill: parent
        rotation: root._spinning ? root._angle : 0

        onPaint: {
            var c = getContext("2d");
            c.reset();
            var w = width;
            var h = height;
            c.lineWidth = Theme.px(2);
            c.lineCap = "round";
            c.lineJoin = "round";
            if (root.status === "complete") {
                c.strokeStyle = Theme.success;
                c.beginPath();
                c.moveTo(w * 0.19, h * 0.52);
                c.lineTo(w * 0.42, h * 0.74);
                c.lineTo(w * 0.84, h * 0.27);
                c.stroke();
            } else if (root.status === "error" || root.status === "warning") {
                c.strokeStyle = root.status === "error" ? Theme.errorText : Theme.warning;
                c.beginPath();
                c.arc(w / 2, h / 2, w * 0.36, 0, Math.PI * 2);
                c.stroke();
                c.beginPath();
                c.moveTo(w / 2, h * 0.28);
                c.lineTo(w / 2, h * 0.53);
                c.stroke();
                c.beginPath();
                c.arc(w / 2, h * 0.69, Theme.px(1), 0, Math.PI * 2);
                c.stroke();
            } else {
                c.strokeStyle = Theme.border;
                c.beginPath();
                c.arc(w / 2, h / 2, w * 0.34, 0, Math.PI * 2);
                c.stroke();
                if (root._spinning) {
                    c.strokeStyle = Theme.accent;
                    c.beginPath();
                    c.arc(w / 2, h / 2, w * 0.34, -Math.PI / 2, Math.PI / 3);
                    c.stroke();
                }
            }
        }
    }

    NumberAnimation on _angle  {
        duration: 1200
        from: 0
        loops: Animation.Infinite
        running: root._spinning && !root.reducedMotion
        to: 360
    }
}
