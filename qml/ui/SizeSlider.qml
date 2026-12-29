import QtQuick
import "../js/Theme.js" as T

// Cover size, in steps: click or drag along it, or turn the wheel.
Item {
    id: root

    property real scale_: 1.0
    property int value: 0
    property int steps: 5

    signal picked(int value)

    implicitWidth: 108 * scale_
    implicitHeight: 26 * scale_

    readonly property real inset: 8 * scale_
    readonly property real span: width - 2 * inset
    readonly property bool active: mouse.containsMouse || mouse.pressed

    Rectangle {
        x: root.inset
        width: root.span
        height: Math.max(2, 3 * root.scale_)
        anchors.verticalCenter: parent.verticalCenter
        radius: height / 2
        color: T.color.glassPress
        Rectangle {
            width: knob.x + knob.width / 2 - root.inset
            height: parent.height
            radius: height / 2
            color: root.active ? T.color.accent : T.color.textDim
        }
    }
    Rectangle {
        id: knob
        width: 12 * root.scale_
        height: width
        radius: width / 2
        anchors.verticalCenter: parent.verticalCenter
        x: root.inset + root.span * root.value / Math.max(1, root.steps - 1) - width / 2
        color: root.active ? T.color.accent : T.color.textMid
        Behavior on x { NumberAnimation { duration: T.anim.fast; easing.type: Easing.OutCubic } }
    }
    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        function choose() {
            const step = Math.round((mouseX - root.inset) / root.span * (root.steps - 1))
            const next = Math.max(0, Math.min(root.steps - 1, step))
            if (next !== root.value)
                root.picked(next)
        }
        onPressed: choose()
        onPositionChanged: if (pressed) choose()
        onWheel: function(wheel) {
            const next = root.value + (wheel.angleDelta.y > 0 ? 1 : wheel.angleDelta.y < 0 ? -1 : 0)
            if (next >= 0 && next < root.steps && next !== root.value)
                root.picked(next)
        }
    }

    Accessible.role: Accessible.Slider
    Accessible.name: "Cover size"
}
