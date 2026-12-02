import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import SAMO 1.0

ColumnLayout {
    id: root
    property int completed: 0
    property string operation: ""
    property bool reducedMotion: false
    property int total: 0
    property bool working: false

    spacing: Theme.px(10)

    Label {
        Layout.fillWidth: true
        color: Theme.secondaryText
        font.pixelSize: Theme.px(14)
        text: root.operation
        wrapMode: Text.WordWrap
    }
    ProgressBar {
        id: bar
        Accessible.name: qsTr("Log collection progress")
        Layout.fillWidth: true
        from: 0
        indeterminate: root.working
        to: Math.max(1, root.total)
        value: root.completed

        background: Rectangle {
            color: Theme.inactiveBackground
            implicitHeight: Theme.px(8)
            radius: height / 2
        }
        contentItem: Item {
            clip: true
            implicitHeight: Theme.px(8)

            Rectangle {
                id: progressFill
                property real travel: -0.35

                color: Theme.accent
                height: parent.height
                radius: height / 2
                width: bar.indeterminate ? parent.width * 0.3 : parent.width * bar.visualPosition
                x: bar.indeterminate ? (root.reducedMotion ? parent.width * 0.35 : travel * parent.width) : 0

                NumberAnimation on travel  {
                    duration: 1400
                    from: -0.35
                    loops: Animation.Infinite
                    objectName: "progressSweep"
                    running: bar.indeterminate && !root.reducedMotion
                    to: 1.05
                }
            }
        }
    }
    Label {
        color: Theme.secondaryText
        font.pixelSize: Theme.px(12)
        text: qsTr("%1 of %2 tasks completed").arg(root.completed).arg(root.total)
    }
}
