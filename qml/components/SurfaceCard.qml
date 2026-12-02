import QtQuick
import SAMO 1.0

Rectangle {
    id: control
    readonly property Item _content: Column {
        id: column
        parent: control
        spacing: Theme.px(10)
        width: Math.max(0, control.width - control.padding * 2)
        x: control.padding
        y: control.padding
    }
    default property alias body: column.data
    property bool outlined: true
    property real padding: Theme.px(18)
    property color surfaceColor: Theme.panel

    border.color: Theme.border
    border.width: outlined ? Theme.px(1) : 0
    color: surfaceColor
    implicitHeight: column.implicitHeight + padding * 2
    implicitWidth: padding * 2
    radius: Theme.px(12)
}
