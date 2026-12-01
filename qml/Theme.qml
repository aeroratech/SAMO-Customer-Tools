pragma Singleton
import QtQuick

QtObject {
    id: root
    readonly property FontMetrics _metrics: FontMetrics {
        font.pixelSize: 14
    }
    readonly property color accent: "#2463eb"
    readonly property color activeText: "#213f69"
    readonly property real baseFontSize: _metrics.font.pixelSize
    readonly property color border: "#e2e8f0"
    readonly property color brand: "#1c3b62"
    readonly property color cablePulse: "#87b8ff"
    readonly property color demoBackground: "#fff1cc"
    readonly property color demoText: "#77520d"
    readonly property color diagramText: "#25476c"
    readonly property color disabledText: "#8290a3"
    readonly property color divider: "#dbe3ed"
    readonly property color errorText: "#b3423c"
    readonly property real fontHeight: _metrics.height
    readonly property color housing: "#43536b"
    readonly property color housingSide: "#344258"
    readonly property color illustrationBackground: "#eaf0f9"
    readonly property color inactiveBackground: "#e0e7f1"
    readonly property color inactiveText: "#75849b"
    readonly property color infoBackground: "#e8effc"
    readonly property color laptopBase: "#8495ac"
    readonly property color lens: "#162639"
    readonly property color lensHousing: "#263449"
    readonly property color lensReflection: "#6086a7"
    readonly property color lensRing: "#8296ad"
    readonly property color muted: "#70809a"
    readonly property color pathText: "#426582"
    readonly property color port: "#142338"
    readonly property color portBorder: "#75b8fc"
    readonly property color screen: "#d9e8fb"
    readonly property color secondaryText: "#68778d"
    readonly property color statusText: "#244a75"
    readonly property color stepTrack: "#dce4ee"
    readonly property color successBackground: "#e5f4ed"
    readonly property color text: "#192941"
    readonly property color white: "#ffffff"
    readonly property color window: "#f3f6fb"

    function px(designPixels) {
        return designPixels * fontHeight / 17;
    }
}
