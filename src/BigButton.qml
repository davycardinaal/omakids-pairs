import QtQuick
import QtQuick.Controls
import QtQuick.Shapes

// A big round button: an emoji on the surface color, or, without one, a play
// triangle on the accent, the one symbol every child knows.
AbstractButton {
    id: control

    property string emoji
    property color color: emoji ? theme.colors.lighter_background : theme.colors.accent

    implicitWidth: 140
    implicitHeight: 140
    focusPolicy: Qt.StrongFocus

    background: Rectangle {
        radius: width / 2
        color: control.color
        scale: control.down ? 0.92 : 1
        border.width: control.visualFocus ? 5 : 0
        border.color: theme.colors.foreground
        Behavior on scale { NumberAnimation { duration: 120; easing.type: Easing.OutBack } }
    }

    contentItem: Item {
        Text {
            anchors.centerIn: parent
            visible: control.emoji !== ""
            text: control.emoji
            font.family: "Noto Color Emoji"
            font.pixelSize: control.height * 0.45
        }

        Shape {
            id: triangle
            visible: control.emoji === ""
            // Nudged right, so the triangle looks centered by its weight.
            x: (parent.width - width) / 2 + width * 0.08
            y: (parent.height - height) / 2
            width: control.width * 0.36
            height: width
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                fillColor: theme.accentForeground
                strokeColor: theme.accentForeground
                strokeWidth: triangle.width * 0.12
                joinStyle: ShapePath.RoundJoin
                startX: 0; startY: 0
                PathLine { x: triangle.width; y: triangle.height / 2 }
                PathLine { x: 0; y: triangle.height }
                PathLine { x: 0; y: 0 }
            }
        }
    }
}
