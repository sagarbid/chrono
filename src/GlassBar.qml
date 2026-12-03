import QtQuick
import QtQuick.Layouts

// A frosted capsule of controls: a segmented 12/24-hour switch, a seconds
// toggle, timers, places, appearance and fullscreen. Everything here also has a keyboard shortcut.
Rectangle {
    id: bar
    property bool fullscreen: false
    signal fullscreenToggled()
    signal timersRequested()
    signal placesRequested()

    implicitHeight: 52
    implicitWidth: row.implicitWidth + 16
    radius: height / 2
    color: theme.glass
    border.width: 1
    border.color: theme.line

    component Segment: Item {
        id: seg
        property string label
        property bool selected: false
        signal clicked()
        Layout.fillHeight: true
        Layout.preferredWidth: text.implicitWidth + 28
        Text {
            id: text
            anchors.centerIn: parent
            text: seg.label
            color: theme.ink
            opacity: seg.selected ? 1 : 0.65
            font.family: backend.fontFamily
            font.pixelSize: 14
            font.weight: Font.Medium
            Behavior on opacity { NumberAnimation { duration: 200 } }
        }
        TapHandler { onTapped: seg.clicked() }
        HoverHandler { cursorShape: Qt.PointingHandCursor }
    }

    RowLayout {
        id: row
        anchors { fill: parent; margins: 8 }
        spacing: 8

        // The sliding highlight is what makes the switch feel physical.
        Item {
            Layout.fillHeight: true
            Layout.preferredWidth: seg12.width + seg24.width
            Rectangle {
                id: thumb
                height: parent.height
                width: backend.use24Hour ? seg24.width : seg12.width
                x: backend.use24Hour ? seg12.width : 0
                radius: height / 2
                color: theme.line
                Behavior on x { NumberAnimation { duration: 320; easing.type: Easing.OutBack; easing.overshoot: 0.6 } }
                Behavior on width { NumberAnimation { duration: 320; easing.type: Easing.OutCubic } }
            }
            Row {
                anchors.fill: parent
                Segment { id: seg12; label: "12 h"; selected: !backend.use24Hour; height: parent.height; width: Layout.preferredWidth; onClicked: if (backend.use24Hour) backend.toggleHourFormat() }
                Segment { id: seg24; label: "24 h"; selected: backend.use24Hour; height: parent.height; width: Layout.preferredWidth; onClicked: if (!backend.use24Hour) backend.toggleHourFormat() }
            }
        }

        Rectangle { Layout.fillHeight: true; Layout.topMargin: 8; Layout.bottomMargin: 8; width: 1; color: theme.line }

        Segment {
            label: qsTr("Seconds")
            selected: backend.showSeconds
            Layout.preferredHeight: 36
            onClicked: backend.toggleSeconds()
            Rectangle {
                anchors.fill: parent
                radius: height / 2
                color: theme.line
                opacity: backend.showSeconds ? 1 : 0
                z: -1
                Behavior on opacity { NumberAnimation { duration: 240 } }
            }
        }

        Segment { label: qsTr("Timers"); onClicked: bar.timersRequested() }
        Segment { label: qsTr("Places"); onClicked: bar.placesRequested() }
        Segment {
            label: backend.appearance === 0 ? qsTr("Light") : backend.appearance === 1 ? qsTr("Dark") : qsTr("Auto")
            onClicked: backend.cycleAppearance()
        }

        Segment {
            label: bar.fullscreen ? qsTr("Exit full screen") : qsTr("Full screen")
            selected: false
            onClicked: bar.fullscreenToggled()
        }
    }
}
