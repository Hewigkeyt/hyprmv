import QtQuick
import QtQuick.Controls

Button {
    id: control
    property string glyph: ""
    property string iconName: ""
    implicitHeight: 40
    hoverEnabled: true
    contentItem: Row {
        spacing: 10
        Item {
            width: 22; height: 22
            FixedIcon { anchors.centerIn: parent; size: 20; visible: control.iconName.length > 0; name: control.iconName; color: control.enabled ? "#ff6188" : "#727072" }
            Text { anchors.fill: parent; visible: control.iconName.length === 0; text: control.glyph; color: control.enabled ? "#ff6188" : "#727072"; font.pixelSize: 17; horizontalAlignment: Text.AlignHCenter }
        }
        Text { text: control.text; color: control.enabled ? "#fcfcfa" : "#727072"; font.pixelSize: 13; verticalAlignment: Text.AlignVCenter }
    }
    HoverHandler { cursorShape: control.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor }
    background: Rectangle {
        radius: 7
        color: control.down ? "#5b585c" : (control.hovered ? "#403e41" : "#2d2a2e")
        border.width: control.activeFocus ? 1 : 0
        border.color: "#ff6188"
    }
}
