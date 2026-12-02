import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import SAMO.Backend 1.0
import "pages"
import "components"
import SAMO 1.0

ApplicationWindow {
    id: window
    property bool _backWhenIdle: false
    property bool _closeAfterCancel: false
    property bool _closeWhenIdle: false
    property bool reducedMotion: false

    color: Theme.window
    font.family: Qt.platform.os === "windows" ? "Segoe UI" : "Sans Serif"
    font.pixelSize: Theme.baseFontSize
    height: Theme.px(760)
    minimumHeight: Theme.px(650)
    minimumWidth: Theme.px(760)
    palette.button: Theme.white
    palette.highlight: Theme.accent
    palette.text: Theme.text
    palette.windowText: Theme.text
    title: qsTr("SAMO Customer Tools")
    visible: true
    width: Theme.px(960)

    function _completeNavigation() {
        if (AppController.busy) {
            return;
        }
        if (_closeWhenIdle) {
            _closeWhenIdle = false;
            _closeAfterCancel = false;
            close();
        } else if (_backWhenIdle) {
            _backWhenIdle = false;
            AppController.back();
        }
    }

    onClosing: function (event) {
        if (AppController.busy || AppController.emailBusy) {
            event.accepted = false;
            if (AppController.busy) {
                _closeAfterCancel = true;
                cancelDialog.open();
            }
        }
    }

    StackLayout {
        anchors.fill: parent
        anchors.margins: Theme.px(24)
        anchors.topMargin: Theme.px(4)
        currentIndex: AppController.page

        ConnectPage {
            controller: AppController
            reducedMotion: window.reducedMotion
        }
        CollectLogsPage {
            controller: AppController
        }
        SupportPage {
            controller: AppController
        }
    }
    ErrorDialog {
        id: messageDialog
    }
    Dialog {
        id: cancelDialog
        anchors.centerIn: parent
        contentHeight: Theme.px(90)
        modal: true
        objectName: "cancelOperationDialog"
        standardButtons: Dialog.Yes | Dialog.No
        title: qsTr("Cancel current operation?")
        width: Math.min(Theme.px(460), window.width - Theme.px(40))

        onAccepted: {
            window._closeWhenIdle = window._closeAfterCancel;
            window._backWhenIdle = !window._closeAfterCancel;
            AppController.cancel();
            window._completeNavigation();
        }
        onRejected: window._closeAfterCancel = false

        contentItem: Label {
            text: qsTr("The current operation will stop. Partial diagnostics will be removed; completed ZIP files remain available.")
            wrapMode: Text.WordWrap
        }
    }
    Dialog {
        id: oversizeDialog
        property string message: ""

        anchors.centerIn: parent
        contentHeight: Theme.px(160)
        modal: true
        standardButtons: Dialog.Yes | Dialog.No
        title: qsTr("Large attachment")
        width: Math.min(Theme.px(480), window.width - Theme.px(40))

        onAccepted: AppController.createEmailDraft(true)

        contentItem: Label {
            text: oversizeDialog.message + "\n\n" + qsTr("Continue opening the draft?")
            wrapMode: Text.WordWrap
        }
    }
    Connections {
        target: AppController

        function onAttachmentWarning(message) {
            oversizeDialog.message = message;
            oversizeDialog.open();
        }
        function onCancellationRequested() {
            cancelDialog.open();
        }
        function onChanged() {
            window._completeNavigation();
        }
        function onCloseRequested() {
            window.close();
        }
        function onNotice(title, message) {
            messageDialog.showMessage(title, message);
        }
    }

    footer: Rectangle {
        color: Theme.white
        implicitHeight: Theme.px(76)

        Rectangle {
            color: Theme.border
            height: Theme.px(1)
            width: parent.width
        }
        RowLayout {
            anchors.fill: parent
            anchors.margins: Theme.px(20)
            spacing: Theme.px(12)

            Button {
                enabled: !AppController.emailBusy
                text: qsTr("Back")
                visible: AppController.page > 0

                onClicked: AppController.back()
            }
            Label {
                Layout.fillWidth: true
                color: Theme.secondaryText
                text: qsTr("Your diagnostic files stay on this computer.")
                wrapMode: Text.WordWrap
            }
            Button {
                enabled: AppController.page === 2 ? !AppController.emailBusy && !AppController.busy : AppController.canNext
                highlighted: true
                text: AppController.page === 2 ? qsTr("Finish") : qsTr("Next →")

                onClicked: AppController.page === 2 ? AppController.finish() : AppController.next()
            }
        }
    }
    header: ColumnLayout {
        spacing: 0

        Rectangle {
            Layout.fillWidth: true
            color: Theme.white
            implicitHeight: Theme.px(76)

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: Theme.px(32)
                anchors.rightMargin: Theme.px(28)

                Label {
                    color: Theme.brand
                    font.bold: true
                    font.pixelSize: Theme.px(28)
                    text: "SAMO"
                }
                Rectangle {
                    color: Theme.divider
                    implicitHeight: Theme.px(26)
                    implicitWidth: Theme.px(1)
                }
                Label {
                    Layout.fillWidth: true
                    font.pixelSize: Theme.px(18)
                    text: qsTr("Customer Tools")
                }
                CheckBox {
                    checked: window.reducedMotion
                    text: qsTr("Reduce motion")

                    onToggled: window.reducedMotion = checked
                }
                Label {
                    color: Theme.muted
                    objectName: "applicationVersion"
                    text: "v" + Qt.application.version
                }
            }
        }
        Rectangle {
            Layout.fillWidth: true
            color: Theme.demoBackground
            implicitHeight: Theme.px(32)
            visible: AppController.demo

            Label {
                anchors.centerIn: parent
                color: Theme.demoText
                font.pixelSize: Theme.px(12)
                text: qsTr("DEVELOPMENT DEMO · Synthetic device and logs · No hardware or email access")
            }
        }
        StepIndicator {
            Layout.fillWidth: true
            Layout.margins: Theme.px(20)
            currentStep: AppController.page
        }
    }
}
