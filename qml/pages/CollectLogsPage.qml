import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import SAMO 1.0
import "../components"

ScrollView {
    id: root
    readonly property bool _working: ["Collecting", "Archiving", "VerifyingArchive"].indexOf(controller.collectionState) >= 0
    required property var controller
    property bool reducedMotion: false

    ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
    clip: true
    contentWidth: availableWidth

    function _stageStatus(index) {
        var state = controller.collectionState;
        var done = controller.completedTasks;
        var total = controller.totalTasks;
        if (index === 0) {
            return controller.deviceState === "Connected" || controller.hasArchive ? "complete" : "idle";
        }
        if (state === "Idle" || state === "Cancelled") {
            return "idle";
        }
        if (index === 1) {
            if (done >= 2) {
                return "complete";
            }
            return state === "Failed" ? "error" : root._working ? "active" : "idle";
        }
        if (index === 2) {
            if (total > 0 && done >= total) {
                return state === "CompletedWithWarnings" ? "warning" : "complete";
            }
            return done >= 2 ? (state === "Failed" ? "error" : root._working ? "active" : "idle") : "idle";
        }
        if (controller.hasArchive) {
            return "complete";
        }
        if (state === "Archiving" || state === "VerifyingArchive") {
            return "active";
        }
        return state === "Failed" && total > 0 && done >= total ? "error" : "idle";
    }

    ColumnLayout {
        spacing: Theme.px(14)
        width: root.availableWidth

        Label {
            Layout.fillWidth: true
            Layout.topMargin: Theme.px(0)
            font.bold: true
            font.pixelSize: Theme.px(26)
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("Collect Diagnostic Logs")
        }
        Label {
            Layout.fillWidth: true
            color: Theme.secondaryText
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("Collect system and camera logs for technical support.")
            wrapMode: Text.WordWrap
        }
        SurfaceCard {
            Layout.alignment: Qt.AlignHCenter
            Layout.fillWidth: true
            Layout.maximumWidth: Theme.px(750)
            Layout.topMargin: Theme.px(4)
            padding: Theme.px(20)

            Repeater {
                model: [qsTr("SAMO connection verified"), qsTr("Camera and device version logs"), qsTr("System diagnostics"), qsTr("Create and verify ZIP archive")]

                delegate: RowLayout {
                    required property int index
                    required property string modelData

                    Layout.fillWidth: true
                    height: Math.max(implicitHeight, Theme.px(32))
                    spacing: Theme.px(16)
                    width: parent.width

                    StatusIcon {
                        reducedMotion: root.reducedMotion
                        status: root._stageStatus(index)
                    }
                    Label {
                        Layout.fillWidth: true
                        color: root._stageStatus(index) === "idle" ? Theme.secondaryText : Theme.text
                        font.pixelSize: Theme.px(15)
                        text: index === 2 && root.controller.collectionState === "CompletedWithWarnings" ? qsTr("Some optional diagnostics were unavailable") : modelData
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }
        ProgressView {
            Layout.alignment: Qt.AlignHCenter
            Layout.fillWidth: true
            Layout.maximumWidth: Theme.px(750)
            completed: root.controller.completedTasks
            objectName: "collectionProgress"
            operation: root.controller.operation || qsTr("Ready to collect. Keep the camera connected until the archive is verified.")
            reducedMotion: root.reducedMotion
            total: root.controller.totalTasks
            working: root._working
        }
        Label {
            Layout.alignment: Qt.AlignHCenter
            Layout.fillWidth: true
            Layout.maximumWidth: Theme.px(750)
            color: Theme.secondaryText
            font.pixelSize: Theme.px(12)
            text: qsTr("The complete camera log folder and approved system diagnostics will be included. Device settings are not changed.")
            wrapMode: Text.WordWrap
        }
        SurfaceCard {
            Layout.alignment: Qt.AlignHCenter
            Layout.fillWidth: true
            Layout.maximumWidth: Theme.px(750)
            outlined: false
            padding: Theme.px(14)
            surfaceColor: Theme.infoBackground
            visible: root.controller.hasArchive

            Label {
                Layout.fillWidth: true
                font.weight: Font.DemiBold
                text: root.controller.archiveName + "  ·  " + root.controller.archiveSize
                textFormat: Text.PlainText
                width: parent.width
                wrapMode: Text.WrapAnywhere
            }
            Label {
                Layout.fillWidth: true
                color: Theme.secondaryText
                font.pixelSize: Theme.px(12)
                text: root.controller.archivePath
                textFormat: Text.PlainText
                width: parent.width
                wrapMode: Text.WrapAnywhere
            }
        }
    }
}
