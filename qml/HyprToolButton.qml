import QtQuick
import QtQuick.Controls

Button {
    id: control
    property string glyph: ""
    property string iconName: ""
    property real glyphFontSize: 18
    property string tip: ""
    // Do not use the name `palette` here: Button inherits a QPalette property,
    // which previously made the glyphs use the platform's black text color.
    property color foregroundColor: "#fcfcfa"
    property color disabledColor: "#727072"
    property color accentColor: "#ff6188"
    property color idleColor: "#2d2a2e"
    property color hoverColor: "#403e41"
    property color pressedColor: "#5b585c"
    implicitWidth: 38
    implicitHeight: 38
    hoverEnabled: true
    ToolTip.visible: hovered && tip.length > 0
    ToolTip.text: tip
    contentItem: Item {
        FixedIcon {
            anchors.centerIn: parent
            size: 19
            visible: control.iconName.length > 0
            name: control.iconName
            color: control.enabled ? ((control.hovered || control.checked) ? control.accentColor : control.foregroundColor) : control.disabledColor
        }
        Text {
            anchors.fill: parent
            visible: control.iconName.length === 0
            text: control.glyph
            color: control.enabled
                ? ((control.hovered || control.checked) ? control.accentColor : control.foregroundColor)
                : control.disabledColor
            font.pixelSize: control.glyphFontSize
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
    }
    HoverHandler { cursorShape: control.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor }
    background: Rectangle {
        radius: 8
        color: control.down ? control.pressedColor
            : (control.checked ? control.hoverColor
               : (control.hovered ? control.hoverColor : control.idleColor))
        border.width: control.activeFocus ? 1 : 0
        border.color: control.accentColor
    }
}
