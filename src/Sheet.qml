import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// A card that fades in over a dimmed window. Children go inside the card.
Rectangle {
    id: sheet
    property bool open: false
    property string title
    default property alias content: body.data
    signal closed()

    anchors.fill: parent
    color: "#66000000"
    opacity: open ? 1 : 0
    visible: opacity > 0
    Behavior on opacity { NumberAnimation { duration: 240 } }
    MouseArea { anchors.fill: parent; onClicked: sheet.closed() }

    Rectangle {
        anchors.centerIn: parent
        width: Math.min(420, sheet.width - 40)
        height: Math.min(sheet.height - 40, column.implicitHeight + 56)
        radius: Math.max(theme.radius, 22)
        color: theme.sheet
        border.color: theme.line
        clip: true
        scale: sheet.open ? 1 : 0.92
        Behavior on scale { NumberAnimation { duration: 320; easing.type: Easing.OutBack; easing.overshoot: 0.7 } }
        MouseArea { anchors.fill: parent } // clicks on the card don't close it

        ColumnLayout {
            id: column
            anchors { fill: parent; margins: 28 }
            spacing: 14
            Label { id: heading; text: sheet.title; font.pixelSize: 20; font.weight: Font.DemiBold }
            // Tall content scrolls instead of running off a short window.
            Flickable {
                id: scroller
                Layout.fillWidth: true
                Layout.preferredHeight: Math.min(body.implicitHeight, sheet.height - 40 - 56 - heading.height - column.spacing)
                contentHeight: body.implicitHeight
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}
                ColumnLayout { id: body; width: scroller.width; spacing: 12 }
            }
        }
    }
}
