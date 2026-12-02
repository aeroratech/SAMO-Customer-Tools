import QtQuick
import QtQuick.Controls
import SAMO 1.0

CheckBox {
    id: control
    focusPolicy: Qt.StrongFocus
    font.pixelSize: Theme.px(13)
    implicitHeight: Math.max(indicator.implicitHeight, contentItem.implicitHeight) + topPadding + bottomPadding
    padding: Theme.px(2)
    spacing: Theme.px(9)

    contentItem: Text {
        color: control.enabled ? Theme.text : Theme.secondaryText
        font: control.font
        leftPadding: control.indicator.width + control.spacing
        renderType: Text.NativeRendering
        text: control.text
        textFormat: Text.PlainText
        verticalAlignment: Text.AlignVCenter
        wrapMode: Text.WordWrap
    }
    indicator: Rectangle {
        border.color: control.checked || control.visualFocus ? Theme.accent : Theme.border
        border.width: control.visualFocus ? Theme.px(2) : Theme.px(1)
        color: control.checked ? Theme.accent : Theme.white
        implicitHeight: Theme.px(18)
        implicitWidth: Theme.px(18)
        opacity: control.enabled ? 1 : 0.5
        radius: Theme.px(4)
        x: control.leftPadding
        y: (control.height - height) / 2

        Canvas {
            anchors.fill: parent
            visible: control.checked

            onPaint: {
                var c = getContext("2d");
                c.reset();
                c.strokeStyle = Theme.white;
                c.lineWidth = Theme.px(2);
                c.lineCap = "round";
                c.lineJoin = "round";
                c.beginPath();
                c.moveTo(width * 0.24, height * 0.51);
                c.lineTo(width * 0.43, height * 0.7);
                c.lineTo(width * 0.78, height * 0.3);
                c.stroke();
            }
        }
    }
}
