import QtQuick
import QtQuick.Controls

// The game: who is playing and their pairs at the top, the cards below, the
// computer's marker on the card it is about to turn, and a cheerful end.
FocusScope {
    id: root

    signal home()
    signal again()

    property int cursor: 0
    property bool keyboard: false
    readonly property int columns: Math.max(1, Math.ceil(Math.sqrt(cards.count)))
    readonly property int rows: Math.ceil(cards.count / columns)
    readonly property real gap: Math.max(10, Math.min(width, height) * 0.018)

    Connections {
        target: game
        function onStarted() {
            root.cursor = 0
            root.keyboard = false
            aim.last = 0
        }
        function onTargetChanged() {
            if (game.target >= 0)
                aim.last = game.target
        }
    }

    Keys.onPressed: (event) => {
        const press = [Qt.Key_Space, Qt.Key_Return, Qt.Key_Enter].includes(event.key)
        if (game.over) {
            if (press && end.ready)
                root.again()
            event.accepted = press
            return
        }
        if (press) {
            root.keyboard = true
            game.flip(root.cursor)
            event.accepted = true
            return
        }
        // Left and Right follow the reading direction, like the mirrored grid.
        const forward = Qt.application.layoutDirection === Qt.RightToLeft ? -1 : 1
        const step = { [Qt.Key_Left]: -forward, [Qt.Key_Right]: forward,
                       [Qt.Key_Up]: -root.columns, [Qt.Key_Down]: root.columns }[event.key]
        if (step === undefined)
            return
        if (root.cursor + step >= 0 && root.cursor + step < cards.count)
            root.cursor += step
        root.keyboard = true
        event.accepted = true
    }

    component PlayerBadge: Rectangle {
        id: badge
        property string avatar
        property int score
        property bool active
        property color tint

        width: content.width + height * 0.7
        radius: height / 2
        color: active ? Qt.tint(theme.colors.lighter_background, Qt.alpha(tint, 0.3)) : theme.colors.lighter_background
        border.width: active ? 5 : 0
        border.color: tint
        opacity: active ? 1 : 0.55
        scale: active ? 1.06 : 0.92
        Behavior on scale { NumberAnimation { duration: 250; easing.type: Easing.OutBack } }
        Behavior on opacity { NumberAnimation { duration: 250 } }

        Row {
            id: content
            anchors.centerIn: parent
            spacing: badge.height * 0.15

            Text {
                id: avatarText
                anchors.verticalCenter: parent.verticalCenter
                text: badge.avatar
                font.family: "Noto Color Emoji"
                font.pixelSize: badge.height * 0.55

                // A little wiggle while it is this player's turn. Not while
                // the board is hidden, where it would only keep redrawing.
                SequentialAnimation on rotation {
                    running: badge.active && badge.visible
                    loops: Animation.Infinite
                    alwaysRunToEnd: true
                    NumberAnimation { to: 10; duration: 250; easing.type: Easing.InOutQuad }
                    NumberAnimation { to: -10; duration: 500; easing.type: Easing.InOutQuad }
                    NumberAnimation { to: 0; duration: 250; easing.type: Easing.InOutQuad }
                    PauseAnimation { duration: 700 }
                }
            }

            Text {
                id: scoreText
                anchors.verticalCenter: parent.verticalCenter
                text: badge.score
                font.pixelSize: badge.height * 0.5
                font.bold: true
                color: theme.colors.foreground
            }

            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: "⭐"
                font.family: "Noto Color Emoji"
                font.pixelSize: badge.height * 0.38
            }
        }

        SequentialAnimation {
            id: bump
            NumberAnimation { target: scoreText; property: "scale"; to: 1.6; duration: 160; easing.type: Easing.OutQuad }
            NumberAnimation { target: scoreText; property: "scale"; to: 1; duration: 300; easing.type: Easing.OutBack }
        }
        onScoreChanged: if (score > 0) bump.start()
    }

    Item {
        id: bar
        anchors { left: parent.left; right: parent.right; top: parent.top }
        height: Math.max(80, root.height * 0.12)

        BigButton {
            anchors.left: parent.left
            anchors.leftMargin: root.gap * 2
            anchors.verticalCenter: parent.verticalCenter
            width: bar.height * 0.8
            height: width
            focusPolicy: Qt.NoFocus
            emoji: "🏠"
            onClicked: root.home()
        }

        Row {
            anchors.centerIn: parent
            spacing: root.gap * 3

            PlayerBadge {
                height: bar.height * 0.72
                avatar: "🧒"
                score: game.childScore
                tint: theme.colors.green
                active: !game.computersTurn && !game.over
            }

            PlayerBadge {
                height: bar.height * 0.72
                visible: game.level > 0
                avatar: "🤖"
                score: game.computerScore
                tint: theme.colors.magenta
                active: game.computersTurn && !game.over
            }
        }
    }

    Item {
        id: area
        anchors { left: parent.left; right: parent.right; top: bar.bottom; bottom: parent.bottom; margins: root.gap * 2 }
        readonly property real cell: Math.max(10, Math.min((width - (root.columns - 1) * root.gap) / root.columns,
                                                           (height - (root.rows - 1) * root.gap) / root.rows))

        Grid {
            id: grid
            anchors.centerIn: parent
            columns: root.columns
            spacing: root.gap

            Repeater {
                id: cards
                model: game

                Card {
                    width: area.cell
                    height: area.cell
                    cursor: root.keyboard && !game.computersTurn && root.cursor === index
                    onTapped: {
                        root.keyboard = false
                        root.cursor = index
                        game.flip(index)
                    }
                }
            }
        }

        // The computer's marker glides to the card it is about to turn.
        Rectangle {
            id: aim
            property int last: 0
            readonly property Item card: cards.count, cards.itemAt(last)
            visible: game.target >= 0 && card !== null
            x: grid.x + (card ? card.x : 0) - root.gap / 2
            y: grid.y + (card ? card.y : 0) - root.gap / 2
            z: 2
            width: area.cell + root.gap
            height: width
            radius: width * 0.2
            color: "transparent"
            border.width: Math.max(6, area.cell * 0.07)
            border.color: theme.colors.magenta
            Behavior on x { NumberAnimation { duration: 500; easing.type: Easing.InOutCubic } }
            Behavior on y { NumberAnimation { duration: 500; easing.type: Easing.InOutCubic } }

            Text {
                x: -width * 0.3
                y: -height * 0.3
                text: "🤖"
                font.family: "Noto Color Emoji"
                font.pixelSize: area.cell * 0.32
            }
        }
    }

    // The end: who won, the pairs each found, and play again or go home.
    Rectangle {
        id: end
        anchors.fill: parent
        visible: opacity > 0
        opacity: game.over ? 1 : 0
        color: Qt.alpha(theme.colors.background, 0.85)
        Behavior on opacity { NumberAnimation { duration: 300 } }

        readonly property int outcome: game.level === 0 ? 0
                                     : Math.sign(game.childScore - game.computerScore) + 2
        // Grows and shrinks with the window, like the start screen.
        readonly property real unit: Math.min(root.width / 1100, root.height / 800)
        // Its buttons and keys wait a moment, so a child who keeps pressing
        // still sees who won.
        readonly property bool ready: game.over && !hold.running
        Timer { id: hold; running: game.over; interval: 1500 }

        Rectangle {
            anchors.centerIn: parent
            width: result.width + 120 * end.unit
            height: result.height + 100 * end.unit
            radius: 40 * end.unit
            color: theme.colors.lighter_background
            enabled: end.ready

            Column {
                id: result
                anchors.centerIn: parent
                spacing: 28 * end.unit

                // 0 alone, 1 the computer won, 2 a draw, 3 the child won.
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: ["🎉", "🤖", "🤝", "🏆"][end.outcome]
                    font.family: "Noto Color Emoji"
                    font.pixelSize: 160 * end.unit

                    transform: Translate { id: hop }
                    SequentialAnimation {
                        running: game.over && root.visible
                        loops: Animation.Infinite
                        NumberAnimation { target: hop; property: "y"; to: -30 * end.unit; duration: 350; easing.type: Easing.OutQuad }
                        NumberAnimation { target: hop; property: "y"; to: 0; duration: 350; easing.type: Easing.InQuad }
                        PauseAnimation { duration: 300 }
                    }
                }

                Label {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: [qsTr("Well done!"), qsTr("The computer won!"), qsTr("It's a draw!"),
                           qsTr("You won!")][end.outcome]
                    textFormat: Text.PlainText
                    font.pixelSize: 56 * end.unit
                    font.bold: true
                    color: theme.colors.foreground
                }

                Row {
                    anchors.horizontalCenter: parent.horizontalCenter
                    visible: game.level > 0
                    spacing: 16 * end.unit

                    Repeater {
                        model: ["🧒", game.childScore, "🤖", game.computerScore]

                        Text {
                            required property var modelData
                            required property int index
                            anchors.verticalCenter: parent.verticalCenter
                            text: modelData
                            font.family: index % 2 === 0 ? "Noto Color Emoji" : Qt.application.font.family
                            font.pixelSize: 48 * end.unit
                            font.bold: true
                            rightPadding: index === 1 ? 40 * end.unit : 0
                            color: theme.colors.foreground
                        }
                    }
                }

                Row {
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: 40 * end.unit

                    BigButton {
                        implicitWidth: 130 * end.unit
                        implicitHeight: 130 * end.unit
                        // Space and Enter on the board play again.
                        focusPolicy: Qt.NoFocus
                        onClicked: root.again()
                    }

                    BigButton {
                        anchors.verticalCenter: parent.verticalCenter
                        implicitWidth: 100 * end.unit
                        implicitHeight: 100 * end.unit
                        focusPolicy: Qt.NoFocus
                        emoji: "🏠"
                        color: theme.colors.background
                        onClicked: root.home()
                    }
                }
            }
        }
    }
}
