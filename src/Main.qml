import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 960
    height: 680
    minimumWidth: 700
    minimumHeight: 360
    visible: true
    title: "Chrono"
    color: theme.backBottom

    Material.theme: win.dark ? Material.Dark : Material.Light
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    // "", "help", "timers" or "places": at most one sheet is open.
    property string panel: ""
    // Idle mode: full screen, dimmed, drifting slowly. Any input leaves it.
    property bool idle: backend.screensaver
    property bool idleGrace: true
    property point idleRest: Qt.point(-1, -1)
    // Controls fade away when the pointer rests, like a lock screen.
    property bool controlsAwake: true
    readonly property bool fullscreen: visibility === Window.FullScreen
    // Typing into a field must not trigger the single-letter shortcuts.
    readonly property bool typing: activeFocusItem !== null && activeFocusItem.hasOwnProperty("cursorPosition")
    readonly property bool roomy: stage.height >= 520
    readonly property real barRoom: win.idle ? 0 : 110
    property int visibilityBeforeIdle: Window.Windowed

    // Around sunrise and sunset the backdrop warms up; at night, "auto" goes dark.
    readonly property bool nightByTheSun: {
        const n = backend.now
        if (weather.hasSun) return n < weather.sunrise || n > weather.sunset
        return n.getHours() < 6 || n.getHours() >= 19
    }
    readonly property bool dark: idle || backend.appearance === 1 || (backend.appearance === 2 && nightByTheSun)
    readonly property real glow: {
        if (!weather.hasSun) return 0
        const n = backend.now.getTime(), span = 45 * 60000
        const d = Math.min(Math.abs(n - weather.sunrise.getTime()), Math.abs(n - weather.sunset.getTime()))
        return d < span ? 1 - d / span : 0
    }
    Binding { target: theme; property: "dark"; value: win.dark }

    function toggleFullscreen() { visibility = fullscreen ? Window.Windowed : Window.FullScreen }
    function togglePanel(name) { panel = panel === name ? "" : name }
    function enterIdle() {
        visibilityBeforeIdle = visibility
        panel = ""
        idleGrace = true
        idleRest = Qt.point(-1, -1)
        graceTimer.restart()
        idle = true
        visibility = Window.FullScreen
    }
    function exitIdle() {
        if (backend.screensaver) { Qt.quit(); return }
        idle = false
        visibility = visibilityBeforeIdle === Window.FullScreen ? Window.FullScreen : Window.Windowed
    }
    // Every shortcut goes through here, so in idle mode the first key just wakes the clock.
    function act(action) { if (idle) { if (!idleGrace) exitIdle() } else action() }

    Component.onCompleted: if (backend.screensaver) { visibility = Window.FullScreen; graceTimer.start() }
    Timer { id: graceTimer; interval: 1200; onTriggered: win.idleGrace = false }

    Shortcut { sequence: "?"; enabled: !win.typing; context: Qt.ApplicationShortcut; onActivated: win.act(() => win.togglePanel("help")) }
    Shortcut { sequence: "Escape"; context: Qt.ApplicationShortcut; onActivated: win.idle ? win.act(() => {}) : win.panel = "" }
    Shortcut { sequence: "Q"; enabled: !win.typing; context: Qt.ApplicationShortcut; onActivated: Qt.quit() }
    // Space belongs to the focused button while a sheet is open.
    Shortcut { sequence: "Space"; enabled: !win.typing && win.panel === ""; context: Qt.ApplicationShortcut; onActivated: win.act(() => backend.toggleHourFormat()) }
    Shortcut { sequence: "S"; enabled: !win.typing; context: Qt.ApplicationShortcut; onActivated: win.act(() => backend.toggleSeconds()) }
    Shortcut { sequence: "T"; enabled: !win.typing; context: Qt.ApplicationShortcut; onActivated: win.act(() => weather.toggleUnit()) }
    Shortcut { sequence: "D"; enabled: !win.typing; context: Qt.ApplicationShortcut; onActivated: win.act(() => backend.cycleDateExtra()) }
    Shortcut { sequence: "M"; enabled: !win.typing; context: Qt.ApplicationShortcut; onActivated: win.act(() => backend.cycleAppearance()) }
    Shortcut { sequence: "A"; enabled: !win.typing; context: Qt.ApplicationShortcut; onActivated: win.act(() => win.togglePanel("timers")) }
    Shortcut { sequence: "P"; enabled: !win.typing; context: Qt.ApplicationShortcut; onActivated: win.act(() => win.togglePanel("places")) }
    Shortcut { sequence: "I"; enabled: !win.typing; context: Qt.ApplicationShortcut; onActivated: win.idle ? win.act(() => {}) : win.enterIdle() }
    Shortcut { sequences: ["F", "F11"]; enabled: !win.typing; context: Qt.ApplicationShortcut; onActivated: win.act(() => win.toggleFullscreen()) }

    HoverHandler {
        cursorShape: win.idle ? Qt.BlankCursor : Qt.ArrowCursor
        onPointChanged: {
            if (win.idle) {
                // Jitter from the full-screen switch isn't a wake-up: while settling,
                // remember where the pointer rests and leave only on a real move.
                if (win.idleGrace || win.idleRest.x < 0) win.idleRest = point.position
                else if (Math.hypot(point.position.x - win.idleRest.x, point.position.y - win.idleRest.y) > 30) win.exitIdle()
            }
            win.controlsAwake = true
            sleepTimer.restart()
        }
    }
    TapHandler { onTapped: if (win.idle) win.exitIdle() }
    Timer { id: sleepTimer; interval: 3000; running: true; onTriggered: win.controlsAwake = false }

    // Right-to-left languages mirror the window; the time itself stays
    // left to right, as clocks are read.
    Item {
        id: stage
        anchors.fill: parent
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        opacity: 0
        scale: 1.04
        Component.onCompleted: intro.start()
        ParallelAnimation {
            id: intro
            NumberAnimation { target: stage; property: "opacity"; to: 1; duration: 1000; easing.type: Easing.OutCubic }
            NumberAnimation { target: stage; property: "scale"; to: 1; duration: 1400; easing.type: Easing.OutQuart }
        }

        Backdrop { anchors.fill: parent; glow: win.glow }

        ColumnLayout {
            id: content
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.verticalCenter: parent.verticalCenter
            // Leave room for the control bar along the bottom edge.
            anchors.verticalCenterOffset: -win.barRoom / 2
            // Sized from the window so the clock stays composed at any size.
            readonly property real size: Math.min(stage.width * 0.21, (stage.height - win.barRoom) * (win.roomy ? 0.28 : 0.34))
            readonly property real cell: size * 0.58
            readonly property real small: Math.max(13, size * 0.1)
            spacing: size * 0.02
            opacity: win.idle ? 0.6 : 1
            Behavior on opacity { NumberAnimation { duration: 800 } }

            // Slow drift while idle, so no pixel stays lit for long.
            property real driftX: 0
            property real driftY: 0
            transform: Translate { x: content.driftX; y: content.driftY }
            SequentialAnimation on driftX {
                running: win.idle; loops: Animation.Infinite
                NumberAnimation { to: stage.width * 0.05; duration: 90000; easing.type: Easing.InOutSine }
                NumberAnimation { to: -stage.width * 0.05; duration: 90000; easing.type: Easing.InOutSine }
            }
            SequentialAnimation on driftY {
                running: win.idle; loops: Animation.Infinite
                NumberAnimation { to: stage.height * 0.04; duration: 70000; easing.type: Easing.InOutSine }
                NumberAnimation { to: -stage.height * 0.04; duration: 70000; easing.type: Easing.InOutSine }
            }

            Text {
                Layout.alignment: Qt.AlignHCenter
                // Reads translator.language so a language switch redraws it.
                text: (translator.language, Qt.locale().toString(backend.now, "dddd, d MMMM")
                       + (backend.extraText !== "" ? "  ·  " + backend.extraText : ""))
                color: theme.ink
                opacity: 0.85
                font.family: backend.fontFamily
                font.pixelSize: Math.max(15, content.size * 0.17)
                font.weight: Font.Medium
            }

            Row {
                id: clock
                Layout.alignment: Qt.AlignHCenter
                LayoutMirroring.enabled: false
                LayoutMirroring.childrenInherit: true
                spacing: 0

                RollingDigit { value: backend.hours.charAt(0); size: content.size; cellWidth: content.cell; textOpacity: 0.95 }
                RollingDigit { value: backend.hours.charAt(1); size: content.size; cellWidth: content.cell; textOpacity: 0.95 }

                // A still colon: Apple's clocks don't blink, so it never competes with the digits.
                Item {
                    width: content.cell * 0.42
                    height: content.size * 1.2
                    Column {
                        anchors.centerIn: parent
                        anchors.verticalCenterOffset: -content.size * 0.04
                        spacing: content.size * 0.2
                        Repeater {
                            model: 2
                            Rectangle {
                                width: content.size * 0.09; height: width; radius: width / 2
                                color: theme.ink; opacity: 0.8
                                anchors.horizontalCenter: parent.horizontalCenter
                            }
                        }
                    }
                }

                RollingDigit { value: backend.minutes.charAt(0); size: content.size; cellWidth: content.cell; textOpacity: 0.95 }
                RollingDigit { value: backend.minutes.charAt(1); size: content.size; cellWidth: content.cell; textOpacity: 0.95 }
            }

            // AM/PM and seconds: quiet, and gone entirely when not wanted.
            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                spacing: content.size * 0.1
                LayoutMirroring.enabled: false
                LayoutMirroring.childrenInherit: true
                visible: !backend.use24Hour || backend.showSeconds
                opacity: 0.7

                Text {
                    visible: !backend.use24Hour
                    Layout.alignment: Qt.AlignVCenter
                    text: backend.period
                    color: theme.ink
                    font.family: backend.fontFamily
                    font.pixelSize: content.size * 0.16
                    font.weight: Font.DemiBold
                    font.letterSpacing: content.size * 0.01
                }
                Row {
                    visible: backend.showSeconds
                    Layout.alignment: Qt.AlignVCenter
                    RollingDigit { value: backend.seconds.charAt(0); size: content.size * 0.2; cellWidth: content.size * 0.12; weight: Font.Medium; animate: false }
                    RollingDigit { value: backend.seconds.charAt(1); size: content.size * 0.2; cellWidth: content.size * 0.12; weight: Font.Medium; animate: false }
                }
            }

            // Place, weather now, and today's range and sun times.
            Text {
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: content.size * 0.06
                visible: weather.available
                text: weather.icon + "  " + weather.city + "  ·  " + weather.temperature
                      + (weather.condition !== "" ? "  ·  " + weather.condition : "")
                color: theme.ink
                opacity: 0.7
                font.family: backend.fontFamily
                font.pixelSize: Math.max(14, content.size * 0.13)
                font.weight: Font.Medium
            }
            Text {
                Layout.alignment: Qt.AlignHCenter
                visible: weather.available && win.roomy
                text: [
                    weather.feelsLike !== "" ? qsTr("Feels like %1").arg(weather.feelsLike) : "",
                    weather.high !== "" ? qsTr("H %1  L %2").arg(weather.high).arg(weather.low) : "",
                    weather.hasSun ? "↑ " + weather.sunriseText + "  ↓ " + weather.sunsetText : ""
                ].filter(s => s !== "").join("   ·   ")
                color: theme.ink
                opacity: 0.5
                font.family: backend.fontFamily
                font.pixelSize: content.small
            }

            // A running timer, and the next calendar event.
            Text {
                Layout.alignment: Qt.AlignHCenter
                visible: timers.active
                text: timers.label + "  " + timers.display + (timers.running ? "" : "  ⏸")
                color: theme.accent
                font.family: backend.fontFamily
                font.pixelSize: Math.max(14, content.size * 0.12)
                font.weight: Font.DemiBold
            }
            Text {
                Layout.alignment: Qt.AlignHCenter
                visible: agenda.available && win.roomy
                text: "▸  " + agenda.next
                color: theme.ink
                opacity: 0.6
                font.family: backend.fontFamily
                font.pixelSize: Math.max(13, content.size * 0.11)
            }

            // Other cities.
            Row {
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: content.size * 0.08
                visible: zones.ids.length > 0 && win.roomy
                spacing: content.size * 0.3
                Repeater {
                    model: zones.entries(backend.now, backend.use24Hour, zones.ids)
                    delegate: Column {
                        required property var modelData
                        spacing: 2
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: modelData.time + (modelData.delta !== 0 ? (modelData.delta > 0 ? " +" : " −") + Math.abs(modelData.delta) : "")
                            color: theme.ink
                            opacity: 0.8
                            font.family: backend.fontFamily
                            font.pixelSize: Math.max(15, content.size * 0.14)
                            font.weight: Font.Medium
                        }
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: modelData.label
                            color: theme.ink
                            opacity: 0.5
                            font.family: backend.fontFamily
                            font.pixelSize: content.small
                        }
                    }
                }
            }
        }

        GlassBar {
            anchors { bottom: parent.bottom; horizontalCenter: parent.horizontalCenter; bottomMargin: 28 }
            fullscreen: win.fullscreen
            onFullscreenToggled: win.toggleFullscreen()
            onTimersRequested: win.togglePanel("timers")
            onPlacesRequested: win.togglePanel("places")
            enabled: !win.idle
            opacity: win.idle ? 0 : (win.controlsAwake || win.panel !== "" ? 1 : 0)
            y: win.controlsAwake ? 0 : 8
            Behavior on opacity { NumberAnimation { duration: 500; easing.type: Easing.InOutQuad } }
            Behavior on y { NumberAnimation { duration: 500; easing.type: Easing.OutCubic } }
        }

        TimersSheet { open: win.panel === "timers"; onClosed: win.panel = "" }
        PlacesSheet { open: win.panel === "places"; onClosed: win.panel = "" }

        Sheet {
            title: qsTr("Shortcuts")
            open: win.panel === "help"
            onClosed: win.panel = ""
            Repeater {
                model: [
                    { k: "Space", v: qsTr("12 / 24 hour") },
                    { k: "S", v: qsTr("Show or hide seconds") },
                    { k: "T", v: qsTr("°C / °F") },
                    { k: "D", v: qsTr("Date extras: week, Hijri") },
                    { k: "M", v: qsTr("Light, dark or auto") },
                    { k: "A", v: qsTr("Timers and alarms") },
                    { k: "P", v: qsTr("Places: city, clocks, calendar") },
                    { k: "I", v: qsTr("Idle mode") },
                    { k: "F", v: qsTr("Full screen") },
                    { k: "?", v: qsTr("This help") },
                    { k: "Q", v: qsTr("Quit") }
                ]
                delegate: RowLayout {
                    required property var modelData
                    Layout.fillWidth: true
                    Label { text: modelData.k; opacity: 0.55; Layout.preferredWidth: 80 }
                    Label { text: modelData.v; Layout.fillWidth: true }
                }
            }
        }
    }
}
