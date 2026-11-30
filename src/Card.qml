import QtQuick

// One card of the board: the accent back with a question mark, the picture on
// the front. It turns over when the game says so, and pops with a burst of
// stars when its pair is found, tinted in the color of who found it.
Item {
    id: card

    // Filled in from the game's model by the board's Repeater.
    required property int index
    required property string face
    required property bool faceUp
    required property bool matched
    required property bool byComputer

    // The keyboard is on this card.
    property bool cursor: false
    signal tapped()

    readonly property color finder: byComputer ? theme.colors.magenta : theme.colors.green
    // Runs from 0 to 1 while the stars fly out.
    property real burst: 0

    z: celebrate.running ? 1 : 0

    Flipable {
        id: flipable
        anchors.fill: parent

        front: Rectangle {
            anchors.fill: parent
            radius: width * 0.18
            color: theme.colors.accent

            Rectangle {
                anchors.fill: parent
                anchors.margins: parent.width * 0.08
                radius: parent.radius * 0.65
                color: "transparent"
                border.width: Math.max(2, parent.width * 0.025)
                border.color: Qt.alpha(theme.accentForeground, 0.25)
            }

            Text {
                anchors.centerIn: parent
                text: "?"
                font.pixelSize: parent.height * 0.5
                font.bold: true
                color: theme.accentForeground
                opacity: 0.45
            }
        }

        back: Rectangle {
            anchors.fill: parent
            radius: width * 0.18
            color: card.matched ? Qt.tint(theme.colors.lighter_background, Qt.alpha(card.finder, 0.35))
                                : theme.colors.lighter_background
            border.width: Math.max(3, width * 0.045)
            border.color: card.matched ? card.finder : theme.colors.accent

            Text {
                anchors.centerIn: parent
                text: card.face
                font.family: "Noto Color Emoji"
                font.pixelSize: parent.height * 0.58
            }
        }

        transform: Rotation {
            origin.x: flipable.width / 2
            origin.y: flipable.height / 2
            axis { x: 0; y: 1; z: 0 }
            angle: card.faceUp ? 180 : 0
            Behavior on angle { NumberAnimation { duration: game.flipDuration; easing.type: Easing.InOutQuad } }
        }
    }

    Rectangle {
        anchors.fill: parent
        anchors.margins: -7
        radius: width * 0.2
        color: "transparent"
        visible: card.cursor
        border.width: 4
        border.color: theme.colors.foreground
    }

    Repeater {
        model: 6

        Text {
            required property int index
            readonly property real direction: index * Math.PI / 3 - Math.PI / 2
            readonly property real distance: card.burst * card.width * 0.8
            x: (card.width - width) / 2 + Math.cos(direction) * distance
            y: (card.height - height) / 2 + Math.sin(direction) * distance
            visible: card.burst > 0 && card.burst < 1
            opacity: 1 - card.burst
            text: "⭐"
            font.family: "Noto Color Emoji"
            font.pixelSize: card.width * 0.22
        }
    }

    ParallelAnimation {
        id: celebrate
        SequentialAnimation {
            NumberAnimation { target: card; property: "scale"; to: 1.18; duration: 180; easing.type: Easing.OutQuad }
            NumberAnimation { target: card; property: "scale"; to: 1; duration: 320; easing.type: Easing.OutBack }
        }
        NumberAnimation { target: card; property: "burst"; from: 0; to: 1; duration: 750; easing.type: Easing.OutCubic }
    }

    onMatchedChanged: if (matched) celebrate.start()

    TapHandler { onTapped: card.tapped() }
    HoverHandler { cursorShape: !card.faceUp && !game.busy ? Qt.PointingHandCursor : Qt.ArrowCursor }
}
