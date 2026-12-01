import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import SAMO 1.0

ColumnLayout {
    property int completed: 0
    property string operation: ""
    property int total: 0
    property bool working: false

    spacing: Theme.px(12)

    Label {
        Layout.fillWidth: true
        font.pixelSize: Theme.px(16)
        text: operation
        wrapMode: Text.WordWrap
    }
    ProgressBar {
        Accessible.name: qsTr("Log collection progress")
        Layout.fillWidth: true
        from: 0
        indeterminate: working
        to: Math.max(1, total)
        value: completed
    }
    Label {
        color: Theme.secondaryText
        text: qsTr("%1 of %2 tasks completed").arg(completed).arg(total)
    }
}
