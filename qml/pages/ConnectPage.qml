import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"
import SAMO 1.0

ScrollView {
    id: root
    required property var controller
    property bool reducedMotion: false

    clip: true
    contentWidth: availableWidth

    ColumnLayout {
        spacing: Theme.px(14)
        width: root.availableWidth

        Label {
            Layout.alignment: Qt.AlignHCenter
            font.bold: true
            font.pixelSize: Theme.px(27)
            text: qsTr("Connect your SAMO")
        }
        Label {
            Layout.fillWidth: true
            color: Theme.secondaryText
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("Please connect your SAMO camera to your computer using a USB data cable.")
            wrapMode: Text.WordWrap
        }
        UsbConnectionAnimation {
            Layout.fillWidth: true
            Layout.preferredHeight: width * 0.35
            connected: root.controller.deviceState === "Connected"
            reducedMotion: root.reducedMotion
        }
        ComboBox {
            Accessible.name: qsTr("Select USB camera")
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: Theme.px(500)
            currentIndex: root.controller.selectedIndex
            displayText: currentIndex < 0 ? qsTr("Select a SAMO device…") : currentText
            model: root.controller.devices
            textRole: "id"
            visible: root.controller.devices.length > 1

            onActivated: root.controller.selectDevice(currentIndex)
        }
        Rectangle {
            Layout.fillWidth: true
            color: root.controller.deviceState === "Connected" ? Theme.successBackground : Theme.infoBackground
            implicitHeight: statusColumn.implicitHeight + 24
            radius: Theme.px(10)

            ColumnLayout {
                id: statusColumn
                anchors.fill: parent
                anchors.margins: Theme.px(12)
                spacing: Theme.px(6)

                Label {
                    Accessible.role: Accessible.StaticText
                    Layout.fillWidth: true
                    color: Theme.statusText
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    text: root.controller.status
                    textFormat: Text.PlainText
                    wrapMode: Text.WordWrap
                }
                Label {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: qsTr("Product: SAMO   ·   Serial: %1   ·   Firmware: %2").arg(root.controller.serial).arg(root.controller.firmware)
                    textFormat: Text.PlainText
                    visible: root.controller.deviceState === "Connected"
                    wrapMode: Text.WordWrap
                }
            }
        }
        Label {
            Layout.alignment: Qt.AlignHCenter
            color: Theme.secondaryText
            text: qsTr("Make sure your SAMO is powered on.")
        }
        RowLayout {
            Layout.alignment: Qt.AlignHCenter

            Button {
                text: qsTr("Troubleshooting")

                onClicked: root.controller.troubleshoot()
            }
            Button {
                enabled: !root.controller.busy
                text: qsTr("Retry Connection")
                visible: root.controller.deviceState !== "Connected"

                onClicked: root.controller.retry()
            }
            Button {
                highlighted: true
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
        modal: true
        standardButtons: Dialog.Yes | Dialog.No
        title: qsTr("Install signed SAMO driver?")
        width: Math.min(Theme.px(470), root.width - Theme.px(20))

        onAccepted: root.controller.installDriver()

        contentItem: Label {
            text: qsTr("Windows will request administrator permission to install the approved ADB driver. Leave the camera connected and accept only the official signed package.")
            wrapMode: Text.WordWrap
        }
    }
}
