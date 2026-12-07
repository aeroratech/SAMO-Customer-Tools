import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import SAMO 1.0
import "../components"

ScrollView {
    id: root
    required property var controller

    ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
    ScrollBar.vertical.objectName: "supportScrollBar"
    ScrollBar.vertical.policy: ScrollBar.AsNeeded
    ScrollBar.vertical.visible: contentHeight > availableHeight
    clip: true
    objectName: "supportPage"
    contentWidth: availableWidth

    function _ensureVisible(item) {
        var flickable = contentItem;
        if (!flickable || flickable.contentY === undefined) {
            return;
        }
        var top = item.mapToItem(flickable.contentItem, 0, 0).y;
        var bottom = top + item.height;
        var margin = Math.min(Theme.px(14), Math.max(0, (flickable.height - item.height) / 2));
        var maximum = Math.max(0, flickable.contentHeight - flickable.height);
        if (top < flickable.contentY + margin) {
            flickable.contentY = Math.max(0, top - margin);
        } else if (bottom > flickable.contentY + flickable.height - margin) {
            flickable.contentY = Math.min(maximum, bottom - flickable.height + margin);
        }
    }

    ColumnLayout {
        spacing: Theme.px(12)
        width: root.availableWidth - Theme.px(20)
        x: Theme.px(10)

        Label {
            Layout.fillWidth: true
            font.bold: true
            font.pixelSize: Theme.px(24)
            text: qsTr("Contact Technical Support")
        }
        Label {
            Layout.fillWidth: true
            color: Theme.secondaryText
            text: qsTr("Create an email draft with your diagnostic logs attached.")
            wrapMode: Text.WordWrap
        }
        Label {
            Layout.topMargin: Theme.px(3)
            font.weight: Font.DemiBold
            text: qsTr("Customer Email *")
        }
        AppTextField {
            Accessible.name: qsTr("Customer Email, required")
            Layout.fillWidth: true
            inputMethodHints: Qt.ImhEmailCharactersOnly
            placeholderText: qsTr("your.email@example.com")
            text: root.controller.customerEmail

            onActiveFocusChanged: if (activeFocus) {
                root._ensureVisible(this);
            }
            onTextEdited: root.controller.customerEmail = text
        }
        Label {
            color: Theme.errorText
            font.pixelSize: Theme.px(12)
            text: qsTr("Enter a valid email address.")
            visible: root.controller.customerEmail.length > 0 && !root.controller.validCustomerEmail
        }
        Label {
            font.weight: Font.DemiBold
            text: qsTr("Issue Description (optional)")
        }
        ScrollView {
            Layout.fillWidth: true
            Layout.preferredHeight: Theme.px(78)
            clip: true

            TextArea {
                id: issue
                Accessible.name: qsTr("Issue Description")
                color: Theme.text
                font.pixelSize: Theme.baseFontSize
                padding: Theme.px(12)
                placeholderText: qsTr("Please describe the issue…")
                placeholderTextColor: Theme.hintText
                selectByMouse: true
                text: root.controller.issueDescription
                wrapMode: TextEdit.Wrap

                onActiveFocusChanged: if (activeFocus) {
                    root._ensureVisible(this);
                }
                onTextChanged: if (activeFocus) {
                    root.controller.issueDescription = text;
                }

                background: Rectangle {
                    border.color: issue.activeFocus ? Theme.accent : Theme.border
                    border.width: issue.activeFocus ? Theme.px(2) : Theme.px(1)
                    color: Theme.white
                    radius: Theme.px(8)
                }
            }
        }
        Label {
            Layout.fillWidth: true
            color: Theme.secondaryText
            font.pixelSize: Theme.px(12)
            text: qsTr("Serial Number: %1").arg(root.controller.serial)
            textFormat: Text.PlainText
            wrapMode: Text.WordWrap
        }
        Label {
            font.weight: Font.DemiBold
            text: qsTr("Attachment")
        }
        SurfaceCard {
            Layout.fillWidth: true
            padding: Theme.px(12)
            surfaceColor: Theme.infoBackground

            Label {
                Layout.fillWidth: true
                font.weight: Font.DemiBold
                text: root.controller.archiveName
                textFormat: Text.PlainText
                width: parent.width
                wrapMode: Text.WrapAnywhere
            }
            Label {
                Layout.fillWidth: true
                color: Theme.secondaryText
                font.pixelSize: Theme.px(12)
                text: root.controller.archiveSize + "  ·  " + root.controller.archivePath
                textFormat: Text.PlainText
                width: parent.width
                wrapMode: Text.WrapAnywhere
            }
        }
        Flow {
            Layout.fillWidth: true
            spacing: Theme.px(8)

            AppButton {
                implicitHeight: Theme.px(36)
                text: qsTr("Open Log Folder")

                onClicked: root.controller.openLogFolder()
            }
            AppButton {
                enabled: root.controller.hasArchive && !root.controller.busy
                implicitHeight: Theme.px(36)
                text: qsTr("Save As")

                onClicked: root.controller.saveAs()
            }
            AppButton {
                enabled: root.controller.hasArchive && !root.controller.busy
                implicitHeight: Theme.px(36)
                text: qsTr("Copy Email Content")

                onClicked: root.controller.copyEmailContent()
            }
        }
        SurfaceCard {
            Layout.fillWidth: true
            outlined: false
            padding: Theme.px(14)
            surfaceColor: Theme.infoBackground

            Label {
                font.weight: Font.DemiBold
                text: qsTr("Log Use and Consent")
                width: parent.width
            }
            Label {
                Layout.fillWidth: true
                color: Theme.secondaryText
                font.pixelSize: Theme.px(12)
                text: root.controller.privacyStatement
                textFormat: Text.PlainText
                width: parent.width
                wrapMode: Text.WordWrap
            }
            AppCheckBox {
                id: sharingConsent
                Accessible.name: text
                Layout.fillWidth: true
                checked: root.controller.sharingConsent
                enabled: root.controller.hasArchive && !root.controller.emailBusy && !root.controller.busy
                objectName: "sharingConsent"
                text: qsTr("I agree to share these logs solely for product troubleshooting.")
                width: parent.width

                onActiveFocusChanged: if (activeFocus) {
                    root._ensureVisible(this);
                }
                onToggled: root.controller.sharingConsent = checked
            }
        }
        Label {
            Layout.fillWidth: true
            color: Theme.secondaryText
            font.pixelSize: Theme.px(12)
            text: root.controller.supportRecipient ? qsTr("To: %1").arg(root.controller.supportRecipient) : qsTr("Support address is pending configuration. Save the ZIP and contact your SAMO representative.")
            textFormat: Text.PlainText
            wrapMode: Text.WordWrap
        }
        Label {
            Layout.fillWidth: true
            color: Theme.secondaryText
            font.pixelSize: Theme.px(12)
            text: qsTr("Your mail client controls the sender account. For webmail, copy the content and attach the ZIP manually. Nothing is uploaded automatically.")
            wrapMode: Text.WordWrap
        }
    }
}
