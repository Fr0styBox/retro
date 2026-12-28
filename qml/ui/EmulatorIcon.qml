import QtQuick
import "../js/Theme.js" as T

// The icon the emulator installed, or its initial until there is one.
Item {
    id: root

    property real scale_: 1.0
    property var emulator: null

    Rectangle {
        anchors.fill: parent
        visible: image.status !== Image.Ready
        radius: width * 0.26
        color: T.color.glassLift
        border.width: 1
        border.color: T.color.lineSoft
        Text {
            anchors.centerIn: parent
            text: root.emulator ? root.emulator.name.charAt(0).toUpperCase() : ""
            font.family: T.font.display
            font.pixelSize: root.height * 0.46
            font.weight: Font.Bold
            color: T.color.textMid
        }
    }
    Image {
        id: image
        anchors.fill: parent
        source: root.emulator ? root.emulator.icon : ""
        sourceSize.width: 128
        sourceSize.height: 128
        fillMode: Image.PreserveAspectFit
        asynchronous: true
    }
}
