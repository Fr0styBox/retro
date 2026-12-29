import QtQuick
import "../js/Theme.js" as T

// A 2:3 cover on its own. Set the width; the height follows. With no
// artwork it is a plain plate carrying the game's name.
Item {
    id: root

    property real scale_: 1.0
    property string art: ""
    property string title: ""
    property string detail: ""      // under the title on the plate
    property bool dimmed: false
    readonly property real radius: width * T.metric.posterCorner

    implicitHeight: Math.round(width * T.metric.posterRatio)
    height: implicitHeight

    Rectangle {
        anchors.fill: parent
        radius: root.radius
        visible: cover.status !== Image.Ready || cover.opacity < 1
        gradient: Gradient {
            GradientStop { position: 0; color: T.color.glassLift }
            GradientStop { position: 1; color: T.color.surface }
        }
    }

    Column {
        visible: cover.missing
        anchors.centerIn: parent
        width: parent.width * 0.82
        spacing: root.width * 0.05

        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            maximumLineCount: 5
            elide: Text.ElideRight
            text: root.title
            font.family: T.font.display
            font.pixelSize: Math.max(8, root.width * 0.115)
            font.weight: Font.Bold
            color: root.dimmed ? T.color.textDim : T.color.textMid
        }
        Text {
            width: parent.width
            visible: text !== ""
            horizontalAlignment: Text.AlignHCenter
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            maximumLineCount: 2
            elide: Text.ElideRight
            text: root.detail
            font.family: T.font.ui
            font.pixelSize: Math.max(7, root.width * 0.075)
            color: T.color.textDim
        }
    }

    Item {
        anchors.fill: parent
        opacity: root.dimmed ? 0.34 : 1
        CoverArt {
            id: cover
            anchors.fill: parent
            art: root.art
        }
    }

    // Keeps dark covers off the background, and pale ones from glaring.
    Rectangle {
        anchors.fill: parent
        radius: root.radius
        color: "transparent"
        border.width: 1
        border.color: Qt.rgba(1, 1, 1, 0.09)
    }
}
