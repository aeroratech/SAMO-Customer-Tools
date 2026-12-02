import QtQuick
import QtQuick.Controls
import SAMO 1.0

Button {
    id: control
    property bool compact: false
    property bool pill: false
    property bool primary: false

    bottomPadding: Theme.px(9)
    focusPolicy: Qt.StrongFocus
    font.pixelSize: Theme.px(control.compact ? 13 : 14)
    font.weight: Font.DemiBold
    hoverEnabled: true
    implicitHeight: Theme.px(control.pill ? 42 : 36)
    implicitWidth: Math.max(Theme.px(control.compact ? 60 : 84), contentItem.implicitWidth + leftPadding + rightPadding)
    leftPadding: Theme.px(control.compact ? 12 : 19)
    rightPadding: Theme.px(control.compact ? 12 : 19)
    topPadding: Theme.px(9)

    background: Rectangle {
        border.color: control.visualFocus ? Theme.accent : control.primary || !control.enabled ? color : Theme.border
        border.width: control.visualFocus ? Theme.px(2) : Theme.px(1)
        color: !control.enabled ? Theme.inactiveBackground : control.primary ? (control.down ? Theme.accentPressed : control.hovered ? Theme.accentHover : Theme.accent) : control.down ? Theme.inactiveBackground : control.hovered ? Theme.panel : Theme.white
        radius: control.pill ? height / 2 : Theme.px(9)
    }
    contentItem: Text {
        color: !control.enabled ? Theme.disabledText : control.primary ? Theme.white : Theme.text
        elide: Text.ElideRight
        font: control.font
        horizontalAlignment: Text.AlignHCenter
        renderType: Text.NativeRendering
        text: control.text
        textFormat: Text.PlainText
        verticalAlignment: Text.AlignVCenter
    }
}
