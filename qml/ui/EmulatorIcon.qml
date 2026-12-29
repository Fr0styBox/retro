import QtQuick
import "../js/Theme.js" as T

// The emulator's own icon. They ship with Retro, named after the
// emulator's id, so one that is not installed yet looks the same.
Item {
    id: root

    property real scale_: 1.0
    property var emulator: null

    // Only for an emulator added without an icon.
    Rectangle {
        anchors.fill: parent
        visible: image.status === Image.Error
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
        source: root.emulator ? Qt.resolvedUrl("icons/emulators/" + root.emulator.id + ".png") : ""
        // Reduced on loading, so the edges are smooth at list size too.
        sourceSize.width: Math.round(width * 2)
        sourceSize.height: Math.round(height * 2)
        fillMode: Image.PreserveAspectFit
        smooth: true
        mipmap: true
        asynchronous: true
    }
}
