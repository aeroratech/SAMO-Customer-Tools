import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import SAMO 1.0
import "../components"

Item {
    id: root

    readonly property bool _compact: height < Theme.px(400)
    readonly property bool _working: ["Collecting", "Archiving", "VerifyingArchive"].indexOf(controller.collectionState) >= 0
    required property var controller
    property bool reducedMotion: false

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

    clip: true

    ColumnLayout {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        spacing: Theme.px(root._compact ? 4 : 8)

        Label {
            Layout.fillWidth: true
            Layout.topMargin: Theme.px(0)
            font.bold: true
            font.pixelSize: Theme.px(root._compact ? 22 : 26)
            horizontalAlignment: Text.AlignHCenter
            objectName: "collectionTitle"
            text: qsTr("Collect Diagnostic Logs")
        }

        Label {
            Layout.fillWidth: true
            color: Theme.secondaryText
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("Collect system and camera logs for technical support.")
            visible: !root._compact
            wrapMode: Text.WordWrap
        }

        SurfaceCard {
            Layout.alignment: Qt.AlignHCenter
            Layout.fillWidth: true
            Layout.maximumWidth: Theme.px(750)
            Layout.topMargin: 0
            objectName: "collectionStages"
            padding: Theme.px(root._compact ? 6 : 14)

            Column {
                spacing: Theme.px(root._compact ? 0 : 6)
                width: parent.width

                Repeater {
                    model: [qsTr("SAMO connection verified"), qsTr("Camera and device version logs"), qsTr("System diagnostics"), qsTr("Create and verify ZIP archive")]

                    delegate: RowLayout {
                        required property int index
                        required property string modelData

                        Layout.fillWidth: true
                        height: Math.max(implicitHeight, Theme.px(root._compact ? 24 : 28))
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
        }

        ProgressView {
            Layout.alignment: Qt.AlignHCenter
            Layout.fillWidth: true
            Layout.maximumWidth: Theme.px(750)
            completed: root.controller.completedTasks
            objectName: "collectionProgress"
            operation: root.controller.operation || qsTr("Ready to collect. Keep the camera connected until the archive is verified.")
            reducedMotion: root.reducedMotion
            spacing: Theme.px(root._compact ? 4 : 10)
            total: root.controller.totalTasks
            working: root._working
        }

        Label {
            Layout.alignment: Qt.AlignHCenter
            Layout.fillWidth: true
            Layout.maximumWidth: Theme.px(750)
            color: Theme.secondaryText
            font.pixelSize: Theme.px(12)
            text: qsTr("Both version files and the complete camera log folder will be included. Device settings are not changed.")
            visible: !root._compact
            wrapMode: Text.WordWrap
        }

        SurfaceCard {
            Layout.alignment: Qt.AlignHCenter
            Layout.fillWidth: true
            Layout.maximumWidth: Theme.px(750)
            ToolTip.text: root.controller.archivePath
            ToolTip.visible: archiveHover.hovered
            objectName: "collectionArchive"
            outlined: false
            padding: Theme.px(root._compact ? 6 : 14)
            surfaceColor: Theme.infoBackground
            visible: root.controller.hasArchive

            Label {
                Layout.fillWidth: true
                elide: Text.ElideMiddle
                font.weight: Font.DemiBold
                text: root.controller.archiveName + "  ·  " + root.controller.archiveSize
                textFormat: Text.PlainText
                width: parent.width
                wrapMode: Text.NoWrap
            }

            Label {
                Layout.fillWidth: true
                color: Theme.secondaryText
                elide: Text.ElideMiddle
                font.pixelSize: Theme.px(12)
                text: root.controller.archivePath
                textFormat: Text.PlainText
                visible: !root._compact
                width: parent.width
                wrapMode: Text.NoWrap
            }

            HoverHandler {
                id: archiveHover

            }
        }
    }
}
