import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import SAMO 1.0

ScrollView {
    id: root
    required property var controller

    clip: true
    contentWidth: availableWidth

    ColumnLayout {
        spacing: Theme.px(12)
        width: root.availableWidth

        Label {
            font.bold: true
            font.pixelSize: Theme.px(27)
            text: qsTr("Share diagnostic logs")
        }
        Label {
            Layout.fillWidth: true
            color: Theme.secondaryText
            text: qsTr("Open a draft in your mail client, review the message, and send it when you are ready.")
            wrapMode: Text.WordWrap
        }
        Label {
            font.bold: true
            text: qsTr("Customer Email *")
        }
        TextField {
            Accessible.name: qsTr("Customer Email, required")
            Layout.fillWidth: true
            inputMethodHints: Qt.ImhEmailCharactersOnly
            placeholderText: qsTr("you@example.com")
            text: root.controller.customerEmail

            onTextEdited: root.controller.customerEmail = text
        }
        Label {
            color: Theme.errorText
            text: qsTr("Enter a valid email address.")
            visible: root.controller.customerEmail.length > 0 && !root.controller.validCustomerEmail
        }
        Label {
            Layout.fillWidth: true
            color: Theme.secondaryText
            font.pixelSize: Theme.px(12)
            text: qsTr("This is a contact address; your mail client controls the sender account.")
            wrapMode: Text.WordWrap
        }
        Label {
            font.bold: true
            text: qsTr("Issue Description (optional)")
        }
        ScrollView {
            Layout.fillWidth: true
            Layout.preferredHeight: Theme.px(88)

            TextArea {
                Accessible.name: qsTr("Issue Description")
                placeholderText: qsTr("Describe what happened and when…")
                text: root.controller.issueDescription
                wrapMode: TextEdit.Wrap

                onTextChanged: if (activeFocus)
                    root.controller.issueDescription = text
            }
        }
        Rectangle {
            Layout.fillWidth: true
            color: Theme.infoBackground
            implicitHeight: details.implicitHeight + 24
            radius: Theme.px(10)

            ColumnLayout {
                id: details
                anchors.fill: parent
                anchors.margins: Theme.px(12)
                spacing: Theme.px(6)

                Label {
                    Layout.fillWidth: true
                    font.bold: true
                    text: qsTr("SAMO · %1 · Firmware %2").arg(root.controller.serial).arg(root.controller.firmware)
                    textFormat: Text.PlainText
                    wrapMode: Text.WordWrap
                }
                Label {
                    Layout.fillWidth: true
                    text: root.controller.archiveName + "  ·  " + root.controller.archiveSize
                    textFormat: Text.PlainText
                    wrapMode: Text.WrapAnywhere
                }
                Label {
                    Layout.fillWidth: true
                    color: Theme.secondaryText
                    font.pixelSize: Theme.px(12)
                    text: root.controller.archivePath
                    textFormat: Text.PlainText
                    wrapMode: Text.WrapAnywhere
                }
            }
        }
        Label {
            Layout.fillWidth: true
            color: Theme.secondaryText
            text: root.controller.supportRecipient ? qsTr("To: %1").arg(root.controller.supportRecipient) : qsTr("Support address is pending configuration. Save the ZIP and contact your SAMO representative.")
            textFormat: Text.PlainText
            wrapMode: Text.WordWrap
        }
        GroupBox {
            Layout.fillWidth: true
            title: qsTr("Log Use and Consent")

            contentItem: ColumnLayout {
                spacing: Theme.px(8)

                Label {
                    Layout.fillWidth: true
                    text: root.controller.privacyStatement
                    textFormat: Text.PlainText
                    wrapMode: Text.WordWrap
                }
                CheckBox {
                    id: sharingConsent
                    Accessible.name: text
                    Layout.fillWidth: true
                    checked: root.controller.sharingConsent
                    enabled: root.controller.hasArchive && !root.controller.emailBusy && !root.controller.busy
                    objectName: "sharingConsent"
                    text: qsTr("I agree to share these logs solely for product troubleshooting.")

                    onToggled: root.controller.sharingConsent = checked
                }
            }
        }
        Flow {
            Layout.fillWidth: true
            spacing: Theme.px(8)

            Button {
                enabled: root.controller.validCustomerEmail && root.controller.hasArchive && root.controller.sharingConsent && !root.controller.emailBusy && !root.controller.busy
                highlighted: true
                objectName: "createEmailDraft"
                text: root.controller.emailBusy ? qsTr("Opening draft…") : qsTr("Create Email Draft")

                onClicked: root.controller.createEmailDraft()
            }
            Button {
                enabled: root.controller.hasArchive && !root.controller.busy
                text: qsTr("Copy Email Content")

                onClicked: root.controller.copyEmailContent()
            }
            Button {
                text: qsTr("Open Log Folder")

                onClicked: root.controller.openLogFolder()
            }
            Button {
                enabled: root.controller.hasArchive && !root.controller.busy
                text: qsTr("Save As")

                onClicked: root.controller.saveAs()
            }
        }
        Label {
            Layout.fillWidth: true
            color: Theme.secondaryText
            text: qsTr("For webmail or an unsupported mail client, copy the email content and attach the saved ZIP manually. Nothing is uploaded automatically.")
            wrapMode: Text.WordWrap
        }
    }
}
