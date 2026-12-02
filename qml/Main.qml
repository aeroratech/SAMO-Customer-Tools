import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import SAMO.Backend 1.0
import SAMO 1.0
import "pages"
import "components"

ApplicationWindow {
    id: window
    property bool _backWhenIdle: false
    property bool _closeAfterCancel: false
    property bool _closeWhenIdle: false
    readonly property bool _collecting: ["Collecting", "Archiving", "VerifyingArchive"].indexOf(AppController.collectionState) >= 0
    readonly property bool _shortWindow: height < Theme.px(540)
    property bool reducedMotion: false

    color: Theme.white
    flags: Qt.Window | Qt.WindowTitleHint | Qt.WindowSystemMenuHint | Qt.WindowMinMaxButtonsHint | Qt.WindowCloseButtonHint
    font.family: Qt.platform.os === "windows" ? "Segoe UI" : "Sans Serif"
    font.pixelSize: Theme.baseFontSize
    height: Theme.px(720)
    minimumHeight: Theme.px(560)
    minimumWidth: Theme.px(720)
    palette.button: Theme.white
    palette.highlight: Theme.accent
    palette.text: Theme.text
    palette.windowText: Theme.text
    title: qsTr("SAMO Customer Tools")
    visible: true
    width: Theme.px(900)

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
    function _statusText() {
        if (AppController.page === 0) {
            return AppController.status;
        }
        if (AppController.page === 1) {
            return AppController.operation || qsTr("Ready to collect diagnostic logs.");
        }
        if (AppController.emailBusy) {
            return qsTr("Opening your email draft…");
        }
        return AppController.sharingConsent ? qsTr("Your logs stay local until you choose to share them.") : qsTr("Read Log Use and Consent below to enable sharing.");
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
        anchors.bottomMargin: Theme.px(4)
        anchors.fill: parent
        anchors.leftMargin: Theme.px(24)
        anchors.rightMargin: Theme.px(24)
        anchors.topMargin: Theme.px(3)
        currentIndex: AppController.page
        objectName: "pageArea"

        ConnectPage {
            controller: AppController
            reducedMotion: window.reducedMotion
        }
        CollectLogsPage {
            controller: AppController
            reducedMotion: window.reducedMotion
        }
        SupportPage {
            controller: AppController
        }
    }
    ErrorDialog {
        id: messageDialog
        parent: Overlay.overlay
    }
    Dialog {
        id: cancelDialog
        anchors.centerIn: parent
        contentHeight: Theme.px(90)
        height: Math.min(implicitHeight, window.height - Theme.px(24))
        modal: true
        objectName: "cancelOperationDialog"
        parent: Overlay.overlay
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
        height: Math.min(implicitHeight, window.height - Theme.px(24))
        modal: true
        parent: Overlay.overlay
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

    footer: ColumnLayout {
        spacing: 0
        width: window.width

        Item {
            Layout.fillWidth: true
            implicitHeight: Theme.px(window._shortWindow ? 56 : 70)
            objectName: "navigationBar"

            RowLayout {
                id: navigation
                readonly property bool compact: window.width < Theme.px(620)

                anchors.fill: parent
                anchors.leftMargin: Theme.px(navigation.compact ? 14 : 28)
                anchors.rightMargin: Theme.px(navigation.compact ? 14 : 28)
                spacing: Theme.px(navigation.compact ? 6 : 10)

                AppButton {
                    compact: navigation.compact
                    pill: true
                    text: qsTr("Troubleshooting")
                    visible: AppController.page === 0

                    onClicked: AppController.troubleshoot()
                }
                AppButton {
                    compact: navigation.compact
                    enabled: !AppController.emailBusy
                    text: qsTr("Back")
                    visible: AppController.page > 0

                    onClicked: AppController.back()
                }
                AppButton {
                    compact: navigation.compact
                    text: qsTr("Cancel")
                    visible: AppController.page === 1 && window._collecting

                    onClicked: AppController.cancel()
                }
                AppButton {
                    compact: navigation.compact
                    enabled: !AppController.busy && AppController.deviceState === "Connected"
                    primary: true
                    text: AppController.collectionState === "Failed" || AppController.collectionState === "Cancelled" ? qsTr("Retry") : qsTr("Collect Logs")
                    visible: AppController.page === 1 && !AppController.hasArchive && !window._collecting

                    onClicked: AppController.collectLogs()
                }
                AppButton {
                    compact: navigation.compact
                    text: navigation.compact ? qsTr("Open Folder") : qsTr("Open Log Folder")
                    visible: AppController.page === 1 && AppController.hasArchive

                    onClicked: AppController.openLogFolder()
                }
                AppButton {
                    compact: navigation.compact
                    enabled: !AppController.busy
                    text: qsTr("Save As")
                    visible: AppController.page === 1 && AppController.hasArchive

                    onClicked: AppController.saveAs()
                }
                Item {
                    Layout.fillWidth: true
                }
                AppButton {
                    compact: navigation.compact
                    enabled: AppController.canNext
                    pill: AppController.page === 0
                    primary: true
                    text: qsTr("Next  →")
                    visible: AppController.page < 2

                    onClicked: AppController.next()
                }
                AppButton {
                    compact: navigation.compact
                    enabled: !AppController.busy && !AppController.emailBusy
                    text: qsTr("Finish")
                    visible: AppController.page === 2

                    onClicked: AppController.finish()
                }
                AppButton {
                    compact: navigation.compact
                    enabled: AppController.page === 2 && AppController.validCustomerEmail && AppController.hasArchive && AppController.sharingConsent && !AppController.emailBusy && !AppController.busy
                    objectName: "createEmailDraft"
                    primary: true
                    text: AppController.emailBusy ? qsTr("Opening draft…") : qsTr("Create Email Draft")
                    visible: AppController.page === 2

                    onClicked: AppController.createEmailDraft()
                }
            }
        }
        Rectangle {
            Layout.fillWidth: true
            color: Theme.white
            implicitHeight: Theme.px(window._shortWindow ? 26 : 30)
            objectName: "applicationStatusBar"

            Rectangle {
                color: Theme.border
                height: Theme.px(1)
                width: parent.width
            }
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: Theme.px(28)
                anchors.rightMargin: Theme.px(24)
                spacing: Theme.px(8)

                Rectangle {
                    color: AppController.deviceState === "Connected" ? Theme.success : Theme.secondaryText
                    implicitHeight: Theme.px(5)
                    implicitWidth: Theme.px(5)
                    radius: width / 2
                }
                Label {
                    Layout.fillWidth: true
                    ToolTip.text: text
                    ToolTip.visible: statusHover.hovered
                    color: Theme.secondaryText
                    elide: Text.ElideRight
                    font.pixelSize: Theme.px(11)
                    text: window._statusText()
                    textFormat: Text.PlainText

                    HoverHandler {
                        id: statusHover
                    }
                }
                AppCheckBox {
                    checked: window.reducedMotion
                    font.pixelSize: Theme.px(11)
                    text: qsTr("Reduce motion")

                    onToggled: window.reducedMotion = checked
                }
            }
        }
    }
    header: ColumnLayout {
        spacing: 0
        width: window.width

        Item {
            Layout.fillWidth: true
            implicitHeight: Theme.px(window._shortWindow ? 54 : AppController.page === 0 ? 72 : 56)

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: Theme.px(28)
                anchors.rightMargin: Theme.px(28)
                spacing: Theme.px(14)

                Label {
                    Layout.fillWidth: true
                    color: Theme.brand
                    elide: Text.ElideRight
                    font.bold: true
                    font.pixelSize: Theme.px(22)
                    text: qsTr("SAMO Customer Tools")
                }
                Rectangle {
                    ToolTip.text: qsTr("Synthetic device and logs. No hardware or email access.")
                    ToolTip.visible: demoHover.hovered
                    color: Theme.demoBackground
                    implicitHeight: Theme.px(23)
                    implicitWidth: Theme.px(52)
                    radius: Theme.px(5)
                    visible: AppController.demo

                    Label {
                        anchors.centerIn: parent
                        color: Theme.demoText
                        font.bold: true
                        font.pixelSize: Theme.px(10)
                        text: qsTr("DEMO")
                    }
                    HoverHandler {
                        id: demoHover
                    }
                }
                Label {
                    color: Theme.secondaryText
                    font.pixelSize: Theme.px(16)
                    objectName: "applicationVersion"
                    text: "v" + Qt.application.version
                }
            }
        }
        Rectangle {
            Layout.fillWidth: true
            Layout.leftMargin: Theme.px(28)
            Layout.rightMargin: Theme.px(28)
            color: Theme.divider
            implicitHeight: Theme.px(1)
        }
        StepIndicator {
            Layout.bottomMargin: Theme.px(window._shortWindow ? 10 : AppController.page === 0 ? 18 : 14)
            Layout.fillWidth: true
            Layout.leftMargin: Theme.px(28)
            Layout.rightMargin: Theme.px(28)
            Layout.topMargin: Theme.px(window._shortWindow ? 10 : AppController.page === 0 ? 18 : 15)
            currentStep: AppController.page
            detailed: AppController.page === 0
        }
    }
}
