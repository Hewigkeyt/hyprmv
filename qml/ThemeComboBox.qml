import QtQuick
import QtQuick.Controls

ComboBox {
    id: control
    property color baseColor: "#2d2a2e"
    property color surfaceColor: "#403e41"
    property color hoverColor: "#5b585c"
    property color textColor: "#fcfcfa"
    property color accentColor: "#ff6188"
    implicitHeight: 38
    hoverEnabled: true
    leftPadding: 12; rightPadding: 34
    contentItem: Text { text: control.displayText; color: control.textColor; verticalAlignment: Text.AlignVCenter; elide: Text.ElideRight }
    indicator: Text { x: control.width - width - 12; anchors.verticalCenter: parent.verticalCenter; text: "⌄"; color: control.accentColor; font.pixelSize: 16 }
    background: Rectangle { radius: 7; color: control.hovered || control.popup.visible ? control.surfaceColor : control.baseColor; border.width: control.activeFocus ? 1 : 0; border.color: control.accentColor }
    delegate: ItemDelegate {
        required property var modelData
        required property int index
        width: control.width; height: 36; hoverEnabled: true
        contentItem: Text { text: modelData; color: parent.highlighted ? control.baseColor : control.textColor; verticalAlignment: Text.AlignVCenter }
        background: Rectangle { color: parent.highlighted ? control.accentColor : (parent.hovered ? control.hoverColor : control.baseColor) }
        onClicked: { control.currentIndex = index; control.activated(index); control.popup.close() }
        HoverHandler { cursorShape: Qt.PointingHandCursor }
    }
    popup: Popup {
        y: control.height + 4; width: control.width
        implicitHeight: Math.min(contentItem.implicitHeight + 8, 320)
        padding: 4
        contentItem: ListView { clip: true; implicitHeight: contentHeight; model: control.delegateModel; currentIndex: control.highlightedIndex; ScrollIndicator.vertical: ScrollIndicator {} }
        background: Rectangle { radius: 8; color: control.baseColor; border.color: control.surfaceColor }
    }
    HoverHandler { cursorShape: Qt.PointingHandCursor }
}
