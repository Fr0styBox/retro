import QtQuick
import "../js/Theme.js" as T

// A row of games under a heading: continue playing, recently added,
// whatever the home screen wants to put in front of you.
//
// Deliberately different from the grid: a click here LAUNCHES rather
// than opening the game page, because the point of a shelf is getting
// into something in one action. Hover shows the play glyph so that
// difference is stated rather than discovered; right-click opens the
// page, which is the grid's inverse.
//
// Hidden entirely when it has nothing in it, so a new library is not
// topped by a row of empty slots.
Item {
    id: root

    property real scale_: 1.0
    property var model: null
    // Where in the model to begin. Continue Playing starts at 1 when
    // the game at 0 is already the featured one above it — the same
    // card twice, a hand's width apart, reads as a bug.
    property int startIndex: 0
    property var covers: null
    property int selectedIndex: -1

    property string title: "CONTINUE PLAYING"
    property string hint: "click to resume"
    // "played" shows when you last played it and for how long;
    // "added" shows when the ROM landed.
    property string meta: "played"

    // The same covers in the same columns as the library.
    property real tile: T.coverSizes[T.coverSizeDefault]
    readonly property int gap: Math.round(T.metric.gap * scale_)
    readonly property int cardWidth: T.tileFor(width, tile * scale_, gap)
    readonly property int fits: T.columnsFor(width, tile * scale_, gap)
    readonly property int shown:
        model ? Math.max(0, Math.min(fits, model.count - startIndex)) : 0
    readonly property bool hasAny: shown > 0
    readonly property int navCount: shown

    function open(index) {
        const game = model.get(index + startIndex)
        if (game)
            detailsRequested(game)
    }

    signal launchRequested(var game)
    signal detailsRequested(var game)
    signal hovered(var game)

    visible: hasAny
    height: hasAny ? header.height + cards.anchors.topMargin + cards.height : 0
    implicitHeight: height

    Row {
        id: header
        anchors.top: parent.top
        anchors.left: parent.left
        height: 18 * root.scale_
        spacing: 9 * root.scale_

        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: root.title
            font.family: T.font.ui
            font.pixelSize: T.size.micro * root.scale_
            font.weight: Font.Bold
            font.letterSpacing: 1.5 * root.scale_
            color: T.color.textDim
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: root.hint
            visible: text !== ""
            font.family: T.font.ui
            font.pixelSize: 9 * root.scale_
            color: T.color.textDim
            opacity: 0.7
        }
    }

    Row {
        id: cards
        anchors.top: header.bottom
        anchors.topMargin: 11 * root.scale_
        anchors.left: parent.left
        spacing: root.gap

        Repeater {
            model: root.shown

            delegate: GameCard {
                // .modelData is the Game itself; the row alone is a
                // wrapper with the roles but none of its methods.
                game: root.model ? root.model.get(index + root.startIndex) : null
                width: root.cardWidth
                height: implicitHeight
                scale_: root.scale_
                covers: root.covers
                selected: index === root.selectedIndex
                clickPlays: true
                note: {
                    if (!game)
                        return ""
                    // Home mixes consoles, so say which one.
                    const parts = [game.collection ? game.collection.abbr : ""]
                    if (root.meta === "added")
                        parts.push(T.lastPlayed(game.added))
                    else
                        parts.push(T.lastPlayed(game.lastPlayed), T.playTime(game.playTime))
                    return parts.filter(part => !!part).join("  ·  ")
                }
                onPointerMoved: root.hovered(game)
                onActivated: root.launchRequested(game)
                onDetailsRequested: root.detailsRequested(game)
            }
        }
    }
}
