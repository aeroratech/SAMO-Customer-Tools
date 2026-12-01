import QtQuick
import QtQuick.Controls
import SAMO 1.0

Item {
    id: root
    property bool connected: false
    property bool reducedMotion: false

    Accessible.name: qsTr("SAMO connection schematic. USB cable connects the vertical left-rear port on the upper housing to the computer.")
    Accessible.role: Accessible.Graphic

    Rectangle {
        anchors.fill: parent
        color: Theme.illustrationBackground
        radius: 14
    }
    Item {
        height: 330
        scale: Math.min(root.width / 900, root.height / 330)
        transformOrigin: Item.TopLeft
        width: 900

        Canvas {
            anchors.fill: parent

            onPaint: {
                var c = getContext("2d");
                c.clearRect(0, 0, width, height);
                c.lineCap = "round";
                c.lineJoin = "round";
                function polygon(points, fill) {
                    c.beginPath();
                    c.moveTo(points[0], points[1]);
                    for (var i = 2; i < points.length; i += 2)
                        c.lineTo(points[i], points[i + 1]);
                    c.closePath();
                    c.fillStyle = fill;
                    c.fill();
                }
                function rect(x, y, w, h, fill) {
                    c.fillStyle = fill;
                    c.fillRect(x, y, w, h);
                }
                function circle(x, y, r, fill, stroke, line) {
                    c.beginPath();
                    c.arc(x, y, r, 0, Math.PI * 2);
                    c.fillStyle = fill;
                    c.fill();
                    if (stroke) {
                        c.strokeStyle = stroke;
                        c.lineWidth = line || 2;
                        c.stroke();
                    }
                }
                // Cable begins at the real upper-housing port, never at the gimbal or lenses.
                c.beginPath();
                c.moveTo(248, 100);
                c.lineTo(217, 100);
                c.quadraticCurveTo(190, 100, 190, 132);
                c.lineTo(190, 260);
                c.quadraticCurveTo(190, 301, 233, 301);
                c.lineTo(573, 301);
                c.quadraticCurveTo(612, 301, 612, 259);
                c.lineTo(612, 227);
                c.lineTo(640, 227);
                c.strokeStyle = Theme.accent;
                c.lineWidth = 5;
                c.stroke();
                // Integrated upper housing, left rear side face and vertical USB opening.
                polygon([230, 80, 278, 58, 447, 58, 473, 80, 473, 137, 230, 137], Theme.housing);
                polygon([230, 80, 278, 58, 278, 115, 230, 137], Theme.housingSide);
                c.strokeStyle = Theme.portBorder;
                c.lineWidth = 3;
                c.beginPath();
                c.moveTo(248, 91);
                c.lineTo(248, 111);
                c.stroke();
                c.strokeStyle = Theme.port;
                c.lineWidth = 7;
                c.beginPath();
                c.moveTo(248, 93);
                c.lineTo(248, 109);
                c.stroke();
                c.beginPath();
                c.moveTo(330, 137);
                c.lineTo(330, 161);
                c.lineTo(300, 180);
                c.lineTo(300, 203);
                c.strokeStyle = Theme.housing;
                c.lineWidth = 21;
                c.stroke();
                rect(278, 183, 146, 89, Theme.housing);
                rect(319, 177, 103, 100, Theme.lensHousing);
                circle(371, 210, 24, Theme.lens, Theme.lensRing, 5);
                circle(365, 203, 8, Theme.lensReflection);
                circle(371, 254, 13, Theme.lens, Theme.lensRing, 4);
                circle(368, 251, 4, Theme.lensReflection);
                rect(638, 97, 217, 127, Theme.housing);
                rect(648, 107, 197, 106, Theme.screen);
                polygon([631, 226, 861, 226, 878, 246, 611, 246], Theme.laptopBase);
                c.fillStyle = Theme.accent;
                c.font = "bold 24px sans-serif";
                c.textAlign = "center";
                c.fillText("USB", 746, 170);
                // Magnified left-rear callout is a diagram detail, not a second port.
                circle(97, 97, 53, "white", Theme.accent, 2);
                rect(66, 65, 63, 64, Theme.housing);
                c.beginPath();
                c.moveTo(97, 80);
                c.lineTo(97, 114);
                c.strokeStyle = Theme.portBorder;
                c.lineWidth = 19;
                c.stroke();
                c.beginPath();
                c.moveTo(97, 80);
                c.lineTo(97, 114);
                c.strokeStyle = Theme.lens;
                c.lineWidth = 12;
                c.stroke();
                c.beginPath();
                c.setLineDash([5, 4]);
                c.moveTo(151, 88);
                c.lineTo(246, 88);
                c.strokeStyle = Theme.accent;
                c.lineWidth = 2;
                c.stroke();
                c.setLineDash([]);
            }
        }
        Rectangle {
            id: plug
            property real offset: 0

            color: Theme.accent
            height: 23
            radius: 4
            width: 23
            x: 218
            y: 89

            SequentialAnimation on offset  {
                loops: Animation.Infinite
                running: !root.connected && !root.reducedMotion

                NumberAnimation {
                    duration: 1100
                    easing.type: Easing.InOutQuad
                    from: 16
                    to: 0
                }
                PauseAnimation {
                    duration: 700
                }
                NumberAnimation {
                    duration: 600
                    from: 0
                    to: 16
                }
            }
            transform: Translate {
                x: -plug.offset
            }
        }
        Rectangle {
            color: Theme.cablePulse
            height: 8
            opacity: 0.3
            radius: 4
            width: 245
            x: 275
            y: 297

            SequentialAnimation on opacity  {
                loops: Animation.Infinite
                running: !root.connected && !root.reducedMotion

                NumberAnimation {
                    duration: 1000
                    from: 0.15
                    to: 0.85
                }
                NumberAnimation {
                    duration: 1000
                    from: 0.85
                    to: 0.15
                }
            }
        }
        Label {
            color: Theme.diagramText
            font.bold: true
            font.pixelSize: 14
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("USB (Left-Rear)")
            width: 157
            x: 20
            y: 163
        }
        Label {
            color: Theme.secondaryText
            font.pixelSize: 12
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("Vertical, built-in")
            width: 157
            x: 20
            y: 184
        }
        Label {
            color: Theme.diagramText
            font.bold: true
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("SAMO Camera")
            width: 180
            x: 280
            y: 312
        }
        Label {
            color: Theme.diagramText
            font.bold: true
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("Computer")
            width: 180
            x: 655
            y: 268
        }
    }
}
