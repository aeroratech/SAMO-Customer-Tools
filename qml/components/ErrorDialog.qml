import QtQuick
import QtQuick.Controls
import SAMO 1.0

Dialog {
    id: root
    property string message: ""

    anchors.centerIn: parent
    height: Math.min(implicitHeight, Math.max(Theme.px(120), parent.height - Theme.px(24)))
    modal: true
    standardButtons: Dialog.Ok
    width: Math.min(Theme.px(540), parent.width - Theme.px(32))

    function showMessage(heading, content) {
        title = heading;
        message = content;
        open();
    }

    contentItem: ScrollView {
        clip: true
        implicitHeight: Math.min(label.implicitHeight + Theme.px(8), Theme.px(350))

        Label {
            id: label
            text: root.message
            textFormat: Text.PlainText
            width: root.availableWidth
            wrapMode: Text.WordWrap
        }
    }
}
