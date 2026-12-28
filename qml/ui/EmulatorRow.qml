import QtQuick
import "../js/Theme.js" as T

// One emulator in the list.
Item {
    id: root

    property real scale_: 1.0
    property var emulator: null
    property bool current: false    // its details are shown
    property bool selected: false   // the keyboard is here

    signal activated()

    implicitHeight: 58 * scale_

    Rectangle {
        anchors.fill: parent
        anchors.topMargin: 2 * root.scale_
        anchors.bottomMargin: 2 * root.scale_
        radius: T.metric.radius * root.scale_
        color: root.current || mouse.containsMouse ? T.color.surfaceUp : "transparent"
        border.width: root.selected ? 1 : 0
        border.color: T.color.accent
        Behavior on color { ColorAnimation { duration: T.anim.fast } }
    }

    EmulatorIcon {
        id: icon
        anchors.verticalCenter: parent.verticalCenter
        anchors.left: parent.left
        anchors.leftMargin: 12 * root.scale_
        width: 34 * root.scale_
        height: width
        scale_: root.scale_
        emulator: root.emulator
    }

    Column {
        anchors.verticalCenter: parent.verticalCenter
        anchors.left: icon.right
        anchors.leftMargin: 13 * root.scale_
        anchors.right: version.left
        anchors.rightMargin: 12 * root.scale_
        spacing: 2 * root.scale_
        Text {
            width: parent.width
            textFormat: Text.PlainText
            text: root.emulator.name
            font.family: T.font.ui
            font.pixelSize: T.size.medium * root.scale_
            font.weight: Font.DemiBold
            color: T.color.text
            elide: Text.ElideRight
        }
        Text {
            width: parent.width
            textFormat: Text.PlainText
            text: root.emulator.consoles
            font.family: T.font.ui
            font.pixelSize: T.size.small * root.scale_
            color: T.color.textDim
            elide: Text.ElideRight
        }
    }

    Text {
        id: version
        anchors.verticalCenter: parent.verticalCenter
        anchors.right: status.left
        anchors.rightMargin: 14 * root.scale_
        width: 118 * root.scale_
        horizontalAlignment: Text.AlignRight
        textFormat: Text.PlainText
        text: root.emulator.installed ? root.emulator.installedVersion : ""
        font.family: T.font.ui
        font.features: T.tabular
        font.pixelSize: T.size.small * root.scale_
        color: T.color.textDim
        elide: Text.ElideRight
    }

    Item {
        id: status
        anchors.verticalCenter: parent.verticalCenter
        anchors.right: parent.right
        anchors.rightMargin: 14 * root.scale_
        width: 128 * root.scale_
        height: mark.height
        StatusMark { id: mark; scale_: root.scale_; emulator: root.emulator }
        ProgressLine {
            anchors.top: mark.bottom
            anchors.topMargin: 5 * root.scale_
            width: parent.width
            scale_: root.scale_
            visible: root.emulator.progress >= 0
            value: root.emulator.progress
        }
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.activated()
    }
}
