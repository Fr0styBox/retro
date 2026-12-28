import QtQuick
import "../js/Theme.js" as T

// Masthead for a console's page: a large mark, the console's name, its
// launch date and how many games you have for it.
//
// The mark is the console's icon from
//     ~/.local/share/pegasus-launcher/cache/consoles/<shortname>.png
// which `pegasus-artwork consoles` fills in, and which you can overwrite
// with your own art. ConsoleMark falls back to the drawn badge for a
// console that has no icon there.
Item {
    id: root

    property real scale_: 1.0
    property var collection: null
    property int gameCount: 0
    // Shown for the whole library, which has no console icon.
    property url glyph: ""
    readonly property var badge: collection
        ? ({ abbr: collection.abbr, brand: collection.brand })
        : ({ abbr: "ALL", brand: "other" })

    readonly property string customImage:
        collection ? collection.icon : ""

    readonly property string brandForGlyph: "glyph"

    implicitHeight: 64 * scale_

    Row {
        anchors.verticalCenter: parent.verticalCenter
        anchors.left: parent.left
        spacing: 14 * root.scale_

        // ── console icon, or the generated mark ──────────────────────
        ConsoleMark {
            anchors.verticalCenter: parent.verticalCenter
            width: 52 * root.scale_
            height: width
            scale_: root.scale_
            abbr: root.badge.abbr
            brand: String(root.glyph) !== "" ? root.brandForGlyph : root.badge.brand
            glyph: root.glyph
            image: root.customImage
            active: true
        }

        // ── name and facts ───────────────────────────────────────────
        Column {
            anchors.verticalCenter: parent.verticalCenter
            spacing: 3 * root.scale_

            Text {
                textFormat: Text.PlainText
                text: root.collection ? root.collection.name : "Library"
                font.family: T.font.display
                font.pixelSize: T.size.title * root.scale_
                font.weight: Font.Bold
                font.letterSpacing: -0.4 * root.scale_
                color: T.color.text
            }

            Row {
                spacing: 10 * root.scale_

                Text {
                    visible: text !== ""
                    textFormat: Text.PlainText
                    text: {
                        if (!root.collection)
                            return ""
                        // Full launch date, not just the year.
                        var d = new Date(root.collection.date)
                        if (isNaN(d.getTime()))
                            return root.collection.date
                        return d.toLocaleDateString(Qt.locale(), "d MMMM yyyy")
                    }
                    font.family: T.font.ui
                    font.features: T.tabular
                    font.pixelSize: T.size.micro * root.scale_
                    color: T.color.textDim
                }
                Text {
                    visible: !!root.collection && root.collection.note !== ""
                    textFormat: Text.PlainText
                    text: root.collection ? root.collection.note : ""
                    font.family: T.font.ui
                    font.pixelSize: T.size.micro * root.scale_
                    color: T.color.textDim
                    opacity: 0.8
                }
                Text {
                    text: T.plural(root.gameCount, "game", "games")
                    font.family: T.font.ui
                    font.features: T.tabular
                    font.pixelSize: T.size.micro * root.scale_
                    font.weight: Font.Medium
                    color: T.color.accent
                }
            }
        }
    }
}
