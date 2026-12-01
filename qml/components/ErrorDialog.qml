import QtQuick
import QtQuick.Controls
import SAMO 1.0

Dialog {
    id: root
    property string message: ""

    anchors.centerIn: parent
    modal: true
    standardButtons: Dialog.Ok
    width: Math.min(Theme.px(540), parent.width - 40)

    function showMessage(heading, content) {
        title = heading;
        message = content;
        open();
    }

    contentItem: ScrollView {
        clip: true
        implicitHeight: Math.min(label.implicitHeight + 8, 350)

        Label {
            id: label
            text: root.message
            textFormat: Text.PlainText
            width: root.availableWidth
            wrapMode: Text.WordWrap
        }
    }
}
