import QtQuick
import "../js/Theme.js" as T

// A cover, drawn 2:3 whatever shape its picture is. The thumbnail provider
// trims, or sets the picture on a backdrop, and rounds the corners.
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
    onArtChanged: late = false

    source: art.startsWith("file:")
            ? "image://covers/" + encodeURIComponent("poster:" + art) : art
    fillMode: Image.PreserveAspectFit
    asynchronous: true
    mipmap: true
    // A little more than is shown, for the hover. In steps, so that small
    // changes in size do not draw every cover again.
    sourceSize.width: Math.max(1, Math.ceil(width * Screen.devicePixelRatio * 1.05 / 40)) * 40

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
