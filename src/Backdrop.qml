import QtQuick

// A still backdrop. Nothing here animates or blurs, so it costs no CPU or GPU
// once drawn. `glow` (0 to 1) warms the bottom edge around sunrise and sunset.
Item {
    property real glow: 0

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: theme.backTop }
            GradientStop { position: 1.0; color: theme.backBottom }
        }
    }
    Rectangle {
        anchors.fill: parent
        opacity: parent.glow * (theme.dark ? 0.35 : 0.5)
        gradient: Gradient {
            GradientStop { position: 0.35; color: "#00FFB25A" }
            GradientStop { position: 1.0; color: "#FFFFB25A" }
        }
    }
}
