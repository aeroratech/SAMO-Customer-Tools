import QtQuick
import QtQuick.Controls
import SAMO 1.0

TextField {
    id: control
    color: Theme.text
    font.pixelSize: Theme.baseFontSize
    implicitHeight: Theme.px(40)
    padding: Theme.px(12)
    placeholderTextColor: Theme.hintText
    selectByMouse: true

    background: Rectangle {
        border.color: control.activeFocus ? Theme.accent : Theme.border
        border.width: control.activeFocus ? Theme.px(2) : Theme.px(1)
        color: Theme.fieldBackground
        radius: Theme.px(8)
    }
}
