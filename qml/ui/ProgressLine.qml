import QtQuick
import "../js/Theme.js" as T

// How far along something is. Without a number to show it stays an
// empty track; the words beside it say what is happening.
Rectangle {
    id: root

    property real scale_: 1.0
    property real value: -1

    implicitHeight: 3 * scale_
    radius: height / 2
    color: T.color.line

    Rectangle {
        height: parent.height
        width: parent.width * Math.max(0, Math.min(1, root.value))
        radius: parent.radius
        color: T.color.accent
    }
}
