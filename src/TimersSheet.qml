import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Sheet {
    id: sheet
    title: qsTr("Timers")

    function addAlarm() {
        if (timers.addAlarm(alarmField.text)) alarmField.clear()
    }

    Label {
        visible: timers.active
        text: timers.label
        opacity: 0.6
    }
    Label {
        visible: timers.active
        text: timers.display
        font.pixelSize: 44
        font.weight: Font.DemiBold
        font.family: backend.fontFamily
    }
    ProgressBar {
        Layout.fillWidth: true
        visible: timers.mode === "countdown" || timers.mode === "pomodoro"
        value: timers.progress
    }
    Label { visible: !timers.active; text: qsTr("Nothing running"); opacity: 0.6 }

    RowLayout {
        Layout.fillWidth: true
        Button { text: qsTr("Stopwatch"); onClicked: timers.startStopwatch() }
        Button { text: qsTr("Pomodoro"); onClicked: timers.startPomodoro() }
    }
    RowLayout {
        Layout.fillWidth: true
        visible: timers.active
        Button { text: timers.running ? qsTr("Pause") : qsTr("Resume"); onClicked: timers.toggle() }
        Button { text: qsTr("Reset"); onClicked: timers.reset() }
    }

    RowLayout {
        Layout.fillWidth: true
        SpinBox { id: minutes; Layout.preferredWidth: 140; from: 1; to: 600; value: 10; editable: true }
        Label { text: qsTr("min"); opacity: 0.6 }
        Item { Layout.fillWidth: true }
        Button { text: qsTr("Start timer"); onClicked: timers.startCountdown(minutes.value) }
    }

    Label { text: qsTr("Daily alarms"); opacity: 0.6; Layout.topMargin: 6 }
    Repeater {
        model: timers.alarms
        delegate: RowLayout {
            required property string modelData
            Layout.fillWidth: true
            Label { text: modelData; font.pixelSize: 18; Layout.fillWidth: true }
            Button { text: "✕"; flat: true; onClicked: timers.removeAlarm(modelData) }
        }
    }
    RowLayout {
        Layout.fillWidth: true
        TextField {
            id: alarmField
            Layout.fillWidth: true
            placeholderText: qsTr("Add an alarm, e.g. 07:30")
            onAccepted: sheet.addAlarm()
        }
        Button { text: qsTr("Add"); onClicked: sheet.addAlarm() }
    }
}
