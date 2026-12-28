import QtQuick
import "../js/Theme.js" as T

// A cover on a tile. Local files go through the thumbnail provider, which
// is much faster than decoding the full scan here.
//
// While one loads the tile stays plain: `missing` is only true once there
// is known to be no artwork, so a stand-in never flashes up in between.
Image {
    id: root

    property string art: ""
    readonly property bool missing: art === "" || status === Image.Error

    // A cover that is ready at once just appears. Only one that kept you
    // waiting fades in.
    property bool late: false

    source: art.startsWith("file:")
            ? "image://covers/" + encodeURIComponent(art) : art
    fillMode: Image.PreserveAspectFit
    asynchronous: true
    // Twice the tile, so it stays sharp on a scaled display.
    sourceSize.width: Math.max(1, Math.round(width * 2))

    opacity: status === Image.Ready ? 1 : 0
    Behavior on opacity {
        enabled: root.late
        NumberAnimation { duration: T.anim.fast }
    }
    Timer {
        interval: 100
        running: root.status === Image.Loading
        onTriggered: root.late = true
    }
}
