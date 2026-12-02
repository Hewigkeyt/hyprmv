import QtQuick
import QtQuick.Controls

Slider {
    id: control
    property color trackColor: "#5b585c"
    property color accentColor: "#ff6188"
    implicitHeight: 30
    background: Rectangle {
        x: control.leftPadding; y: control.topPadding + control.availableHeight / 2 - 2
        width: control.availableWidth; height: 4; radius: 2; color: control.trackColor
        Rectangle { width: control.visualPosition * parent.width; height: parent.height; radius: 2; color: control.accentColor }
    }
    handle: Rectangle {
        x: control.leftPadding + control.visualPosition * (control.availableWidth - width)
        y: control.topPadding + control.availableHeight / 2 - height / 2
        width: control.pressed ? 18 : 16; height: width; radius: width / 2
        color: control.accentColor; border.width: 2; border.color: "#fcfcfa"
    }
    HoverHandler { cursorShape: Qt.PointingHandCursor }
}
