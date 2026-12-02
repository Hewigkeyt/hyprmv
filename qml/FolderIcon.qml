import QtQuick

Item {
    id: root
    implicitWidth: 72
    implicitHeight: 58
    property color color: "#ff6188"
    Image {
        anchors.fill: parent
        source: "image://theme/folder?pack=" + viewer.iconTheme
        sourceSize: Qt.size(72, 58)
        fillMode: Image.PreserveAspectFit
    }
}
