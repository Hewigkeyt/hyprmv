import QtQuick
import QtQuick.Controls

Button {
    id: control
    property bool selected: false
    implicitWidth: 76
    implicitHeight: 32
    hoverEnabled: true
    contentItem: Text {
        text: control.text
        color: !control.enabled ? "#727072" : (control.selected ? "#fcfcfa" : "#c1c0c0")
        font.pixelSize: 12
        font.bold: control.selected
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
    background: Rectangle {
        radius: 7
        color: control.selected ? "#5b585c" : (control.hovered ? "#403e41" : "transparent")
        border.width: control.selected ? 1 : 0
        border.color: "#ff6188"
    }
    HoverHandler { cursorShape: control.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor }
}
