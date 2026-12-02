import QtQuick
import QtQuick.Controls

SpinBox {
    id: control
    editable: true
    from: 0; to: 50000
    implicitWidth: 60; implicitHeight: 30
    property color baseColor: "#2d2a2e"
    property color surfaceColor: "#403e41"
    property color textColor: "#fcfcfa"
    property color accentColor: "#ff6188"
    contentItem: TextInput {
        text: control.textFromValue(control.value, control.locale)
        color: control.textColor; selectionColor: control.accentColor
        selectedTextColor: control.baseColor
        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
        readOnly: !control.editable; validator: control.validator; inputMethodHints: Qt.ImhFormattedNumbersOnly
        onEditingFinished: control.value = control.valueFromText(text, control.locale)
    }
    up.indicator: Rectangle {
        x: control.width - width; width: 16; height: control.height / 2
        color: control.up.pressed ? control.accentColor : control.surfaceColor
        Text { anchors.centerIn: parent; text: "+"; color: control.textColor; font.pixelSize: 10 }
        HoverHandler { cursorShape: Qt.PointingHandCursor }
    }
    down.indicator: Rectangle {
        x: control.width - width; y: control.height / 2; width: 16; height: control.height / 2
        color: control.down.pressed ? control.accentColor : control.surfaceColor
        Text { anchors.centerIn: parent; text: "−"; color: control.textColor; font.pixelSize: 10 }
        HoverHandler { cursorShape: Qt.PointingHandCursor }
    }
    background: Rectangle { radius: 6; color: control.baseColor; border.width: control.activeFocus ? 1 : 0; border.color: control.accentColor }
}
