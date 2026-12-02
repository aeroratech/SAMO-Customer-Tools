pragma Singleton
import QtQuick

QtObject {
    id: root
    readonly property FontMetrics _metrics: FontMetrics {
        font.pixelSize: 14
    }
    readonly property color accent: "#0964f5"
    readonly property color accentHover: "#0056df"
    readonly property color accentPressed: "#0045b8"
    readonly property color activeText: "#172033"
    readonly property real baseFontSize: _metrics.font.pixelSize
    readonly property color border: "#d9e1ed"
    readonly property color brand: "#111827"
    readonly property color cablePulse: "#87b8ff"
    readonly property color demoBackground: "#fff1cc"
    readonly property color demoText: "#77520d"
    readonly property color diagramText: "#25476c"
    readonly property color disabledText: "#a3a9b3"
    readonly property color divider: "#dce3ee"
    readonly property color errorText: "#b3423c"
    readonly property color fieldBackground: "#ffffff"
    readonly property real fontHeight: _metrics.height
    readonly property color hintText: "#939cac"
    readonly property color housing: "#43536b"
    readonly property color housingSide: "#344258"
    readonly property color illustrationBackground: "#edf4ff"
    readonly property color illustrationShadow: "#d2e3ff"
    readonly property color inactiveBackground: "#eff1f5"
    readonly property color inactiveText: "#75849b"
    readonly property color infoBackground: "#f3f7fd"
    readonly property color laptopBase: "#8495ac"
    readonly property color lens: "#162639"
    readonly property color lensHighlight: "#c0d3eb"
    readonly property color lensHousing: "#263449"
    readonly property color lensReflection: "#6086a7"
    readonly property color lensRing: "#8296ad"
    readonly property color muted: "#70809a"
    readonly property color panel: "#f6f8fc"
    readonly property color pathText: "#426582"
    readonly property color port: "#142338"
    readonly property color portBorder: "#75b8fc"
    readonly property color screen: "#d9e8fb"
    readonly property color secondaryText: "#5f6879"
    readonly property color statusText: "#26354b"
    readonly property color steelDark: "#314967"
    readonly property color steelLight: "#839abb"
    readonly property color stepTrack: "#dce4ee"
    readonly property color success: "#15956b"
    readonly property color successBackground: "#e5f4ed"
    readonly property color text: "#172033"
    readonly property color warning: "#9d710e"
    readonly property color white: "#ffffff"
    readonly property color window: "#ffffff"

    function px(designPixels) {
        return designPixels * baseFontSize / 14;
    }
}
