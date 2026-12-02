import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"
import SAMO 1.0

ScrollView {
    id: root
    required property var controller

    clip: true
    contentWidth: availableWidth

    ColumnLayout {
        spacing: Theme.px(20)
        width: root.availableWidth

        Label {
            font.bold: true
            font.pixelSize: Theme.px(27)
            text: qsTr("Collect diagnostic logs")
        }
        Label {
            Layout.fillWidth: true
            color: Theme.secondaryText
            text: qsTr("Collect approved, read-only diagnostics from this camera. Keep the USB cable connected until collection finishes.")
            wrapMode: Text.WordWrap
        }
        Rectangle {
            Layout.fillWidth: true
            color: Theme.infoBackground
            implicitHeight: Theme.px(76)
            radius: Theme.px(10)

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: Theme.px(16)

                Label {
                    font.bold: true
                    text: qsTr("SAMO  ·  %1").arg(root.controller.serial)
                    textFormat: Text.PlainText
                }
                Label {
                    color: Theme.secondaryText
                    text: qsTr("Firmware %1  ·  %2").arg(root.controller.firmware).arg(root.controller.buildName)
                    textFormat: Text.PlainText
                }
            }
        }
        Label {
            Layout.fillWidth: true
            color: Theme.secondaryText
            text: qsTr("Diagnostics include the complete /data/camera folder, device version and approved system status. All files and subfolders in the camera log directory will be included.")
            wrapMode: Text.WordWrap
        }
        ProgressView {
            Layout.fillWidth: true
            completed: root.controller.completedTasks
            operation: root.controller.operation || qsTr("Ready to collect. No files have been copied yet.")
            total: root.controller.totalTasks
            working: root.controller.busy
        }
        Label {
            color: Theme.accent
            font.bold: true
            text: root.controller.collectionState
        }
        RowLayout {
            Button {
                enabled: !root.controller.busy && root.controller.deviceState === "Connected"
                highlighted: true
                text: root.controller.collectionState === "Failed" || root.controller.collectionState === "Cancelled" ? qsTr("Retry") : qsTr("Collect Logs")

                onClicked: root.controller.collectLogs()
            }
            Button {
                text: qsTr("Cancel")
                visible: root.controller.busy

                onClicked: root.controller.cancel()
            }
            Button {
                text: qsTr("Open Log Folder")
                visible: root.controller.hasArchive

                onClicked: root.controller.openLogFolder()
            }
            Button {
                text: qsTr("Save As")
                visible: root.controller.hasArchive

                onClicked: root.controller.saveAs()
            }
        }
        Label {
            Layout.fillWidth: true
            color: Theme.pathText
            text: root.controller.archiveName + "  (" + root.controller.archiveSize + ")\n" + root.controller.archivePath
            textFormat: Text.PlainText
            visible: root.controller.hasArchive
            wrapMode: Text.WrapAnywhere
        }
    }
}
