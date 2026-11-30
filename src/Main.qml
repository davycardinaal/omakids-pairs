import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 1100
    height: 800
    minimumWidth: 640
    minimumHeight: 480
    visible: true
    title: qsTr("Pairs")
    color: theme.colors.background

    Material.theme: theme.colors.mode === "light" ? Material.Light : Material.Dark
    Material.accent: theme.colors.accent

    property bool playing: false
    property bool helpVisible: false
    // The open help takes the keys, so only closing it works; then they go
    // back to the screen underneath.
    onHelpVisibleChanged: (helpVisible ? help : playing ? board : start).forceActiveFocus()

    // Plays what the start screen shows, which is also what Play again repeats.
    function play() {
        game.start(start.pairs, start.level)
        win.playing = true
        board.forceActiveFocus()
    }

    function home() {
        win.playing = false
        start.forceActiveFocus()
    }

    // Q alone would let a child mashing the keyboard close the game.
    Shortcut { sequence: "Ctrl+Q"; context: Qt.ApplicationShortcut; onActivated: Qt.quit() }
    Shortcut { sequence: "?"; context: Qt.ApplicationShortcut; onActivated: win.helpVisible = !win.helpVisible }
    Shortcut {
        sequence: "Escape"
        context: Qt.ApplicationShortcut
        onActivated: win.helpVisible ? win.helpVisible = false : win.home()
    }

    // Right-to-left languages mirror the window; the Translator sets the
    // application's layout direction.
    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        StartScreen {
            id: start
            anchors.fill: parent
            visible: !win.playing
            focus: true
            onPlay: win.play()
        }

        BoardScreen {
            id: board
            anchors.fill: parent
            visible: win.playing
            onHome: win.home()
            onAgain: win.play()
        }

        // The keys, for the grown-up at the keyboard.
        Rectangle {
            id: help
            anchors.fill: parent
            visible: win.helpVisible
            color: Qt.rgba(0, 0, 0, 0.6)
            Keys.onPressed: (event) => event.accepted = true

            // A MouseArea rather than a TapHandler: it keeps the click from
            // also turning the card underneath.
            MouseArea { anchors.fill: parent; onClicked: win.helpVisible = false }

            Rectangle {
                anchors.centerIn: parent
                width: keys.implicitWidth + 80
                height: keys.implicitHeight + 80
                radius: 32
                color: theme.colors.lighter_background

                GridLayout {
                    id: keys
                    anchors.centerIn: parent
                    columns: 2
                    columnSpacing: 32
                    rowSpacing: 14

                    // Key and what it does, in turns.
                    Repeater {
                        model: [
                            "← ↑ → ↓", qsTr("Choose a card"),
                            "Tab", qsTr("Go to the next button"),
                            "Space  Enter", qsTr("Turn the card over, or press the button"),
                            "Esc", qsTr("Back to the start"),
                            "Ctrl+Q", qsTr("Quit"),
                            "?", qsTr("Show or hide this help")
                        ]

                        Label {
                            required property string modelData
                            required property int index
                            text: modelData
                            textFormat: Text.PlainText
                            font.pixelSize: 22
                            font.bold: index % 2 === 0
                            color: index % 2 === 0 ? theme.colors.accent : theme.colors.foreground
                        }
                    }
                }
            }
        }
    }
}
