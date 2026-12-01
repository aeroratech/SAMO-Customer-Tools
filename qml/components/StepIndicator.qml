import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import SAMO 1.0

RowLayout {
    id: root
    property int currentStep: 0

    spacing: Theme.px(12)

    Repeater {
        model: [qsTr("Connect"), qsTr("Collect Logs"), qsTr("Support")]

        delegate: RowLayout {
            required property int index
            required property string modelData

            Layout.fillWidth: true
            spacing: Theme.px(10)

            Rectangle {
                color: index <= root.currentStep ? Theme.accent : Theme.inactiveBackground
                implicitHeight: Theme.px(30)
                implicitWidth: Theme.px(30)
                radius: Theme.px(15)

                Label {
                    anchors.centerIn: parent
                    color: index <= root.currentStep ? Theme.white : Theme.inactiveText
                    font.bold: true
                    text: (index + 1).toString()
                }
            }
            Label {
                color: index <= root.currentStep ? Theme.activeText : Theme.disabledText
                font.bold: index === root.currentStep
                text: modelData
            }
            Rectangle {
                Layout.fillWidth: true
                color: index < root.currentStep ? Theme.accent : Theme.stepTrack
                implicitHeight: Theme.px(2)
                visible: index < 2
            }
        }
    }
}
