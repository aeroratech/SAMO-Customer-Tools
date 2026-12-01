import QtQuick
import QtQuick.Controls
import SAMO 1.0

Item {
    id: root
    readonly property bool _ready: controller !== null
    property var controller: null

    height: Theme.fontHeight * 4
    width: Theme.fontHeight * 20

    function retry() {
        if (_ready) {
            controller.retry();
            retryRequested();
        }
    }
    signal retryRequested

    Button {
        anchors.centerIn: parent
        enabled: root._ready
        text: qsTr("Retry Connection")

        onClicked: root.retry()
    }
    Connections {
        target: root.controller

        // Prefer declarative bindings for presentation state.
        function onChanged() {
        }
    }
}
