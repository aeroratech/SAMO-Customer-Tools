import QtQuick
import QtQuick.Controls
import SAMO 1.0

Item {
    id: root
    property bool connected: false
    property bool reducedMotion: false

    implicitHeight: Theme.px(312)
    implicitWidth: Theme.px(900)

    Image {
        id: artwork
        anchors.fill: parent
        fillMode: Image.PreserveAspectFit
        objectName: "connectionArtwork"
        smooth: true
        source: "../assets/connection-illustration.png"
    }
    Item {
        id: diagram
        anchors.centerIn: parent
        height: 312
        scale: Math.min(root.width / width, root.height / height)
        width: 900

        // The shaded artwork is instructional. Only controller verification changes device state.
        Rectangle {
            property real offset: 0

            color: Theme.accent
            height: 11
            radius: 3
            visible: !root.connected
            width: 9
            x: 249
            y: 122 + offset

            SequentialAnimation on offset  {
                loops: Animation.Infinite
                running: !root.connected && !root.reducedMotion

                NumberAnimation {
                    duration: 1100
                    easing.type: Easing.InOutQuad
                    from: 9
                    to: 0
                }
                PauseAnimation {
                    duration: 700
                }
                NumberAnimation {
                    duration: 600
                    from: 0
                    to: 9
                }
            }
        }
        Rectangle {
            color: Theme.cablePulse
            height: 3
            opacity: 0
            radius: 2
            width: 170
            x: 300
            y: 253

            SequentialAnimation on opacity  {
                loops: Animation.Infinite
                running: !root.connected && !root.reducedMotion

                NumberAnimation {
                    duration: 1100
                    from: 0
                    to: 0.8
                }
                NumberAnimation {
                    duration: 1100
                    from: 0.8
                    to: 0
                }
            }
        }
        Label {
            color: Theme.text
            font.bold: true
            font.pixelSize: 15
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("USB\n(Left-Rear,\nBuilt-in)")
            width: 150
            x: 45
            y: 151
        }
        Label {
            color: Theme.text
            font.pixelSize: 18
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("SAMO Camera")
            width: 190
            x: 260
            y: 278
        }
        Label {
            color: Theme.text
            font.pixelSize: 18
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("Computer")
            width: 190
            x: 605
            y: 278
        }
    }
}
