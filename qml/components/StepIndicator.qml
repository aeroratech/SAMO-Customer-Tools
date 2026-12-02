import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import SAMO 1.0

RowLayout {
    id: root
    readonly property bool _compact: width < Theme.px(650)
    readonly property bool _narrow: width < Theme.px(500)
    property int currentStep: 0
    property bool detailed: true

    spacing: Theme.px(root._narrow ? 6 : root._compact ? 10 : 16)

    Repeater {
        model: [qsTr("Connect"), qsTr("Collect Logs"), qsTr("Support")]

        delegate: RowLayout {
            required property int index
            required property string modelData

            Layout.fillWidth: !root.detailed || index < 2
            Layout.preferredWidth: root.detailed ? -1 : (index === 0 ? root.width * 0.35 - root.spacing : index === 1 ? root.width * 0.37 - root.spacing : root.width * 0.28)
            spacing: Theme.px(root._narrow ? 6 : root._compact ? 8 : 10)

            Rectangle {
                color: index === root.currentStep ? Theme.accent : index < root.currentStep || !root.detailed ? Theme.inactiveBackground : Theme.white
                implicitHeight: Theme.px(root._narrow ? 22 : root._compact ? 24 : root.detailed ? 31 : 24)
                implicitWidth: Theme.px(root._narrow ? 22 : root._compact ? 24 : root.detailed ? 31 : 24)
                radius: width / 2
                visible: !root.detailed || index <= root.currentStep

                Label {
                    anchors.centerIn: parent
                    color: index === root.currentStep ? Theme.white : Theme.secondaryText
                    font.bold: true
                    font.pixelSize: Theme.px(root._narrow ? 13 : root.detailed ? 17 : 14)
                    text: index < root.currentStep ? "✓" : (index + 1).toString()
                }
            }
            Label {
                color: index === root.currentStep ? Theme.text : Theme.secondaryText
                font.pixelSize: Theme.px(root._narrow ? 12 : root._compact ? 14 : root.detailed ? 18 : 16)
                font.weight: index === root.currentStep ? Font.Bold : Font.Normal
                text: root.detailed && index > root.currentStep ? (index + 1).toString() + ". " + modelData : modelData
            }
            Item {
                Layout.fillWidth: true
                visible: !root.detailed || index < 2
            }
            Label {
                Layout.rightMargin: Theme.px(6)
                color: Theme.secondaryText
                font.pixelSize: Theme.px(root._narrow ? 22 : root._compact ? 25 : 29)
                text: "›"
                visible: root.detailed && index < 2
            }
        }
    }
}
