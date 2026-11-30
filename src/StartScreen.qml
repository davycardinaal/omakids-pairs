import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Two choices in pictures, then play: how many cards, and who to play
// against (alone, or the computer with one to three brains).
FocusScope {
    id: root

    signal play()

    property int pairs: 6
    property int level: 0
    // Grows with the window, so the tiles stay big on a large screen, and
    // shrinks with it, so a small tiled window still shows everything.
    readonly property real unit: Math.min(width / 1100, height / 800)

    ColumnLayout {
        anchors.centerIn: parent
        spacing: 44 * root.unit

        Label {
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("Pairs")
            textFormat: Text.PlainText
            font.pixelSize: 72 * root.unit
            font.bold: true
            color: theme.colors.accent
        }

        // Board sizes: 12, 20 and 30 cards, drawn as their grid.
        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 28 * root.unit

            Repeater {
                model: [6, 10, 15]

                ChoiceTile {
                    id: size
                    required property int modelData
                    required property int index
                    readonly property int columns: Math.ceil(Math.sqrt(modelData * 2))
                    readonly property int rows: modelData * 2 / columns
                    readonly property real dot: Math.min(130 * root.unit / columns, 96 * root.unit / rows) - 6

                    implicitWidth: 200 * root.unit
                    implicitHeight: 150 * root.unit
                    focus: index === 0
                    checked: root.pairs === modelData
                    onClicked: root.pairs = modelData

                    contentItem: Item {
                        Grid {
                            anchors.centerIn: parent
                            columns: size.columns
                            spacing: 6

                            Repeater {
                                model: size.modelData * 2

                                Rectangle {
                                    width: size.dot
                                    height: size.dot
                                    radius: size.dot * 0.25
                                    color: theme.colors.accent
                                }
                            }
                        }
                    }
                }
            }
        }

        // Opponents: the child alone, or the computer that remembers more
        // with every brain. Stars are kept for the pairs a player finds.
        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 28 * root.unit

            Repeater {
                model: 4

                ChoiceTile {
                    required property int index
                    implicitWidth: 150 * root.unit
                    implicitHeight: 150 * root.unit
                    checked: root.level === index
                    onClicked: root.level = index

                    contentItem: Item {
                        Column {
                            anchors.centerIn: parent

                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: index === 0 ? "🧒" : "🤖"
                                font.family: "Noto Color Emoji"
                                font.pixelSize: 64 * root.unit
                            }

                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: "🧠".repeat(index)
                                font.family: "Noto Color Emoji"
                                font.pixelSize: 24 * root.unit
                            }
                        }
                    }
                }
            }
        }

        BigButton {
            Layout.alignment: Qt.AlignHCenter
            implicitWidth: 140 * root.unit
            implicitHeight: 140 * root.unit
            onClicked: root.play()
        }
    }
}
