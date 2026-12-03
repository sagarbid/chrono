import QtQuick

// One digit that glides up and fades out while the next settles in from below.
Item {
    id: root
    property string value: "0"
    property string previous: value
    property real cellWidth: 100
    property real size: 120
    property color textColor: theme.ink
    property int weight: Font.DemiBold
    property real textOpacity: 1
    // Off for fast-changing digits: a roll every second keeps the renderer busy.
    property bool animate: true

    width: cellWidth
    height: size * 1.2
    clip: true

    component Glyph: Text {
        width: root.width
        height: root.height
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        color: root.textColor
        font.family: backend.fontFamily
        font.pixelSize: root.size
        font.weight: root.weight
        font.letterSpacing: -root.size * 0.02
    }

    Glyph { id: outgoing; text: root.previous; opacity: 0 }
    Glyph { id: incoming; text: root.value; opacity: root.textOpacity }

    property string lastValue: value
    onValueChanged: {
        previous = lastValue
        lastValue = value
        // Hidden or non-animated digits just swap; running animations on them
        // would still wake the render loop every second.
        if (animate && visible) roll.restart()
    }

    ParallelAnimation {
        id: roll
        NumberAnimation { target: outgoing; property: "y"; from: 0; to: -root.height * 0.45; duration: 600; easing.type: Easing.OutQuart }
        NumberAnimation { target: outgoing; property: "opacity"; from: root.textOpacity; to: 0; duration: 380; easing.type: Easing.OutQuad }
        NumberAnimation { target: incoming; property: "y"; from: root.height * 0.45; to: 0; duration: 700; easing.type: Easing.OutQuart }
        NumberAnimation { target: incoming; property: "opacity"; from: 0; to: root.textOpacity; duration: 520; easing.type: Easing.OutQuad }
    }
}
