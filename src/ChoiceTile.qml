import QtQuick
import QtQuick.Controls

// A big rounded choice on the start screen; the screen decides which is
// checked.
AbstractButton {
    id: control
    focusPolicy: Qt.StrongFocus

    background: Item {
        scale: control.down ? 0.94 : control.checked ? 1.06 : 1
        Behavior on scale { NumberAnimation { duration: 150; easing.type: Easing.OutBack } }

        Rectangle {
            anchors.fill: parent
            radius: height * 0.2
            color: control.checked ? Qt.tint(theme.colors.lighter_background, Qt.alpha(theme.colors.accent, 0.25))
                                   : theme.colors.lighter_background
            border.width: control.checked ? 6 : 0
            border.color: theme.colors.accent
        }

        // Keyboard focus, a ring around the tile.
        Rectangle {
            anchors.fill: parent
            anchors.margins: -8
            radius: height * 0.22
            color: "transparent"
            visible: control.visualFocus
            border.width: 3
            border.color: theme.colors.foreground
        }
    }
}
