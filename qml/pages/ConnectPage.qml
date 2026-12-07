import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import SAMO 1.0
import "../components"

Item {
    id: root
    readonly property bool _connected: controller.deviceState === "Connected"
    readonly property bool _error: ["Error", "UnsupportedDevice", "AdbUnauthorized", "AdbOffline"].indexOf(controller.deviceState) >= 0
    required property var controller
    property bool reducedMotion: false

    clip: true

    ColumnLayout {
        anchors.fill: parent
        spacing: Theme.px(10)

        UsbConnectionAnimation {
            Layout.fillHeight: true
            Layout.fillWidth: true
            Layout.maximumHeight: root.width * 312 / 900
            Layout.minimumHeight: 0
            Layout.preferredHeight: Layout.maximumHeight
            connected: root._connected
            objectName: "connectionIllustration"
            reducedMotion: root.reducedMotion
        }
        Label {
            Layout.fillWidth: true
            Layout.topMargin: 0
            font.bold: true
            font.pixelSize: Theme.px(25)
            horizontalAlignment: Text.AlignHCenter
            objectName: "connectTitle"
            text: qsTr("Connect your SAMO")
        }
        Label {
            Layout.fillWidth: true
            color: Theme.secondaryText
            horizontalAlignment: Text.AlignHCenter
            objectName: "connectionInstruction"
            text: qsTr("Please connect your SAMO camera to your computer using a USB data cable.")
            wrapMode: Text.WordWrap
        }
        ComboBox {
            Accessible.name: qsTr("Select USB camera")
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: Math.min(Theme.px(500), root.width)
            currentIndex: root.controller.selectedIndex
            displayText: currentIndex < 0 ? qsTr("Select a SAMO device…") : currentText
            model: root.controller.devices
            objectName: "deviceSelector"
            textRole: "id"
            visible: root.controller.devices.length > 1

            onActivated: root.controller.selectDevice(currentIndex)
        }
        SurfaceCard {
            Layout.fillWidth: true
            Layout.topMargin: Theme.px(2)
            objectName: "connectionStatus"
            outlined: false
            padding: Theme.px(14)
            surfaceColor: Theme.infoBackground

            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.px(12)
                width: parent.width

                StatusIcon {
                    reducedMotion: root.reducedMotion
                    status: root._connected ? "complete" : root._error ? "error" : "waiting"
                }

                Label {
                    Layout.fillWidth: true
                    font.pixelSize: Theme.px(16)
                    font.weight: Font.DemiBold
                    text: root.controller.status
                    textFormat: Text.PlainText
                    wrapMode: Text.WordWrap
                }
            }

            Label {
                Layout.fillWidth: true
                color: Theme.secondaryText
                text: root._connected ? qsTr("Serial: %1").arg(root.controller.serial) : qsTr("Make sure your SAMO is powered on.")
                textFormat: Text.PlainText
                width: parent.width
                wrapMode: Text.WordWrap
            }
        }
        Flow {
            Layout.fillWidth: true
            objectName: "connectionActions"
            spacing: Theme.px(8)
            visible: root._error || root.controller.deviceState === "DriverMissing"

            AppButton {
                enabled: !root.controller.busy
                text: qsTr("Retry Connection")

                onClicked: root.controller.retry()
            }

            AppButton {
                primary: true
                text: qsTr("Install Driver")
                visible: root.controller.deviceState === "DriverMissing"

                onClicked: driverConsent.open()
            }
        }
    }

    Dialog {
        id: driverConsent

        anchors.centerIn: parent
        contentHeight: Theme.px(120)
        height: Math.min(implicitHeight, parent.height - Theme.px(24))
        modal: true
        parent: Overlay.overlay
        standardButtons: Dialog.Yes | Dialog.No
        title: qsTr("Install signed SAMO driver?")
        width: Math.min(Theme.px(470), root.width - Theme.px(20))

        contentItem: Label {
            text: qsTr("Windows will request administrator permission to install the approved ADB driver. Leave the camera connected and accept only the official signed package.")
            wrapMode: Text.WordWrap
        }

        onAccepted: root.controller.installDriver()
    }
}
