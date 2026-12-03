import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Sheet {
    id: sheet
    title: qsTr("Places")
    property bool zoneMissing: false

    function addZone() {
        zoneMissing = !zones.add(zoneField.text)
        if (!zoneMissing) zoneField.clear()
    }

    Label { text: qsTr("Weather location"); opacity: 0.6 }
    Label {
        text: weather.city !== "" ? weather.city : qsTr("Locating…")
        font.pixelSize: 20
    }
    RowLayout {
        Layout.fillWidth: true
        TextField {
            id: cityField
            Layout.fillWidth: true
            placeholderText: qsTr("Set a city")
            onAccepted: { weather.setCity(text); clear() }
        }
        Button { text: qsTr("Set"); onClicked: { weather.setCity(cityField.text); cityField.clear() } }
    }
    Button { visible: weather.manual; text: qsTr("Use my IP location"); flat: true; onClicked: weather.useAutomaticLocation() }
    Label { visible: weather.note !== ""; text: weather.note; color: Material.color(Material.Red) }

    Label { text: qsTr("World clocks"); opacity: 0.6; Layout.topMargin: 6 }
    Repeater {
        model: zones.ids
        delegate: RowLayout {
            required property string modelData
            Layout.fillWidth: true
            Label { text: zones.label(modelData); font.pixelSize: 18; Layout.fillWidth: true }
            Button { text: "✕"; flat: true; onClicked: zones.remove(modelData) }
        }
    }
    RowLayout {
        Layout.fillWidth: true
        TextField {
            id: zoneField
            Layout.fillWidth: true
            placeholderText: qsTr("Add a city, e.g. Tokyo")
            onAccepted: sheet.addZone()
        }
        Button { text: qsTr("Add"); onClicked: sheet.addZone() }
    }
    Label { visible: sheet.zoneMissing; text: qsTr("No such city, or the list is full"); color: Material.color(Material.Red) }

    Label { text: qsTr("Calendar"); opacity: 0.6; Layout.topMargin: 6 }
    Label {
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        text: agenda.linked ? qsTr("Linked. Your next event shows under the clock.")
                            : qsTr("Paste an iCal link (in Google Calendar: Settings, Integrate calendar, secret address in iCal format).")
    }
    RowLayout {
        Layout.fillWidth: true
        TextField {
            id: calendarField
            Layout.fillWidth: true
            echoMode: TextInput.Password // it's a secret link
            placeholderText: "https://…"
            onAccepted: { agenda.setUrl(text); clear() }
        }
        Button { text: agenda.linked ? qsTr("Replace") : qsTr("Link"); onClicked: { agenda.setUrl(calendarField.text); calendarField.clear() } }
    }
    Button { visible: agenda.linked; text: qsTr("Unlink calendar"); flat: true; onClicked: agenda.setUrl("") }
}
