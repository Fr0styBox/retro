import QtQuick
import "../js/Theme.js" as T

// An emulator's status, the same everywhere it appears. A filled dot is
// something that is there; a ring is something that is not.
Row {
    id: root

    property real scale_: 1.0
    property var emulator: null

    readonly property string status: emulator ? emulator.status : ""
    readonly property color tint: status === "installed" ? T.color.good
        : status === "updateAvailable" ? T.color.gold
        : status === "failed" ? T.color.bad
        : status === "downloading" || status === "installing" ? T.color.accent
        : T.color.textDim

    spacing: 7 * scale_

    Rectangle {
        anchors.verticalCenter: parent.verticalCenter
        width: 8 * root.scale_
        height: width
        radius: width / 2
        color: root.status === "missing" || root.status === "queued"
               || root.status === "unsupported" ? "transparent" : root.tint
        border.width: 1
        border.color: root.tint
    }
    Text {
        anchors.verticalCenter: parent.verticalCenter
        text: root.emulator ? root.emulator.statusText : ""
        font.family: T.font.ui
        font.pixelSize: T.size.small * root.scale_
        color: root.status === "missing" || root.status === "unsupported"
               ? T.color.textDim : T.color.textMid
    }
}
