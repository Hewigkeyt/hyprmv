import QtQuick
import QtQuick.Shapes

Shape {
    id: root
    property string name: ""
    property real size: 20
    property color color: "#fcfcfa"
    property real strokeWidth: Math.max(1.4, size / 12)
    width: size; height: size
    preferredRendererType: Shape.CurveRenderer

    readonly property string path1: {
        if (name === "go-previous") return "m15 18-6-6 6-6"
        if (name === "go-next") return "m9 18 6-6-6-6"
        if (name === "go-up") return "m18 15-6-6-6 6"
        if (name === "go-home") return "M3 11 12 3l9 8v9a1 1 0 0 1-1 1h-5v-7H9v7H4a1 1 0 0 1-1-1z"
        if (name === "media-playback-start") return "M6 4l14 8-14 8z"
        if (name === "media-playback-pause") return "M8 5v14M16 5v14"
        if (name === "document-properties") return "M12 22a10 10 0 1 0 0-20 10 10 0 0 0 0 20"
        if (name === "applications-system") return "M14.7 6.3a1 1 0 0 0 0 1.4l1.2 1.2a1 1 0 0 0 1.4 0l2.8-2.8a6 6 0 0 1-7.9 7.9l-7.4 7.4a2.1 2.1 0 0 1-3-3l7.4-7.4a6 6 0 0 1 7.9-7.9z"
        if (name === "settings") return "M9.7 4.1a2.34 2.34 0 0 1 4.6 0 2.34 2.34 0 0 0 3.3 1.9 2.34 2.34 0 0 1 2.4 4.1 2.34 2.34 0 0 0 0 3.8 2.34 2.34 0 0 1-2.4 4.1 2.34 2.34 0 0 0-3.3 1.9 2.34 2.34 0 0 1-4.6 0 2.34 2.34 0 0 0-3.3-1.9A2.34 2.34 0 0 1 4 13.9a2.34 2.34 0 0 0 0-3.8A2.34 2.34 0 0 1 6.4 6a2.34 2.34 0 0 0 3.3-1.9"
        if (name === "window-close") return "M18 6 6 18M6 6l12 12"
        if (name === "view-preview") return "M3 5h18v14H3zM8 5v14M16 5v14"
        if (name === "zoom-in" || name === "zoom-out") return "M11 19a8 8 0 1 1 0-16 8 8 0 0 1 0 16M21 21l-4.35-4.35"
        if (name === "zoom-fit-best") return "M8 3H3v5M16 3h5v5M8 21H3v-5M16 21h5v-5"
        if (name === "object-rotate-left") return "M3 12a9 9 0 1 0 3-6.7L3 8M3 3v5h5"
        if (name === "object-rotate-right") return "M21 12a9 9 0 1 1-3-6.7L21 8M21 3v5h-5"
        if (name === "object-flip-horizontal") return "M12 3v18M8 7 3 12l5 5zM16 7l5 5-5 5z"
        if (name === "transform-crop") return "M6 2v14a2 2 0 0 0 2 2h14M2 6h14a2 2 0 0 1 2 2v14"
        if (name === "image-resize") return "M15 3h6v6M21 3l-7 7M9 21H3v-6M3 21l7-7"
        if (name === "image-adjust-colours") return "M12 3v18M12 3a9 9 0 0 1 0 18"
        if (name === "edit-undo") return "M9 7 4 12l5 5M4 12h9a7 7 0 0 1 7 7"
        if (name === "edit-redo") return "m15 7 5 5-5 5M20 12h-9a7 7 0 0 0-7 7"
        if (name === "document-save") return "M5 3h12l4 4v14H3V3zM7 3v6h10V3M7 21v-7h10v7"
        if (name === "document-save-as") return "M5 3h12l4 4v6M7 3v6h10V3M3 3v18h9M14 19l5-5 2 2-5 5h-2z"
        if (name === "edit-clear") return "M3 6h18M8 6V4h8v2M19 6l-1 15H6L5 6M10 11v6M14 11v6"
        return "M5 12h14"
    }
    readonly property string path2: name === "document-properties" ? "M12 11v5M12 8h.01"
        : name === "settings" ? "M9 12a3 3 0 1 0 6 0 3 3 0 0 0-6 0"
        : name === "zoom-in" ? "M8 11h6M11 8v6"
        : name === "zoom-out" ? "M8 11h6" : ""

    ShapePath { strokeColor: root.color; strokeWidth: root.strokeWidth; fillColor: "transparent"; capStyle: ShapePath.RoundCap; joinStyle: ShapePath.RoundJoin; scale: Qt.size(root.size / 24, root.size / 24); PathSvg { path: root.path1 } }
    ShapePath { strokeColor: root.color; strokeWidth: root.strokeWidth; fillColor: "transparent"; capStyle: ShapePath.RoundCap; joinStyle: ShapePath.RoundJoin; scale: Qt.size(root.size / 24, root.size / 24); PathSvg { path: root.path2 } }
}
