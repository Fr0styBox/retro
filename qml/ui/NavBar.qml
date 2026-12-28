import QtQuick
import "../js/Theme.js" as T

// The places in the app, as a row of large tabs across the top bar.
// `tabs` is a list of { key, label }; the one matching `current` is lit.
Row {
    id: root

    property real scale_: 1.0
    property var tabs: []
    property string current: ""

    signal selected(string key)

    spacing: 6 * root.scale_

    Repeater {
        model: root.tabs

        delegate: Item {
            id: tab
            readonly property bool active: modelData.key === root.current

            width: label.implicitWidth + 24 * root.scale_
            height: root.height

            Text {
                id: label
                anchors.centerIn: parent
                textFormat: Text.PlainText
                text: modelData.label
                font.family: T.font.display
                font.pixelSize: T.size.large * root.scale_
                font.weight: Font.Bold
                font.letterSpacing: 0.4 * root.scale_
                color: tab.active ? T.color.accent
                     : mouse.containsMouse ? T.color.text : T.color.textMid
                Behavior on color { ColorAnimation { duration: T.anim.fast } }
            }

            Rectangle {
                anchors.top: label.bottom
                anchors.topMargin: 5 * root.scale_
                anchors.horizontalCenter: label.horizontalCenter
                width: label.implicitWidth
                height: 3 * root.scale_
                radius: height / 2
                color: T.color.accent
                visible: tab.active
            }

            MouseArea {
                id: mouse
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: root.selected(modelData.key)
            }
        }
    }
}
