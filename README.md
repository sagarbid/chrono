# Chrono

An elegant animated clock for [Omarchy](https://omarchy.org), written in C++ and Qt Quick. Big rolling digits, and around them the things you glance at a clock for: weather, the next calendar event, other time zones, timers.

![Chrono, light](docs/screenshots/light.png)

<p>
  <img src="docs/screenshots/dark.png" width="49%" alt="Dark mode with the Hijri date">
  <img src="docs/screenshots/idle.png" width="49%" alt="Idle mode">
</p>

## Features

- **Rolling digits** that glide to the next value, a still colon, optional seconds, 12 or 24 hour.
- **Weather** for your city: temperature, condition, feels-like, today's high and low, sunrise and sunset. °C or °F.
- **Sun-aware look.** The backdrop warms around sunrise and sunset, and *Auto* appearance goes dark at night.
- **Timers.** Stopwatch, countdown, pomodoro (25 / 5, with a long break after four), and daily alarms, with desktop notifications.
- **World clocks** for up to four cities.
- **Next calendar event** from any iCal link (Google Calendar works) or local `.ics` files.
- **Date extras:** week number and day of the year, or the Hijri date.
- **Idle mode:** full screen, dimmed, with the clock drifting slowly so no pixel stays lit.
- Follows your Omarchy theme accent, Hyprland rounding and language.

<p>
  <img src="docs/screenshots/timers.png" width="49%" alt="Timers and alarms">
  <img src="docs/screenshots/places.png" width="49%" alt="Places: weather city, world clocks and calendar">
</p>

## Install

On Arch or Omarchy:

```sh
git clone https://github.com/sagarbid/chrono
cd chrono
bin/install
```

That builds the app and installs it as a package with `makepkg`, so it appears in your launcher and removes cleanly with `pacman -R chrono`. It needs `qt6-base`, `qt6-declarative` and `qt6-wayland`. Timer and alarm notifications use `notify-send` (from `libnotify`), and the alarm sound uses `paplay` (from `libpulse`) if present.

To just build and run it:

```sh
bin/build
build/bin/chrono
```

## Keyboard

Everything in the control bar also has a key. Press `?` in the app for this list.

| Key | Action |
|---|---|
| `Space` | 12 / 24 hour |
| `S` | Show or hide seconds |
| `T` | °C / °F |
| `D` | Date extras: week, Hijri |
| `M` | Light, dark or auto |
| `A` | Timers and alarms |
| `P` | Places: city, world clocks, calendar |
| `I` | Idle mode |
| `F` / `F11` | Full screen |
| `?` | Shortcuts |
| `Q` | Quit |

## Setting up

**Location.** By default the city comes from your IP address. Press `P` and type a city to use that instead; *Use my IP location* switches back.

**World clocks.** In `P`, add a city by name (`Tokyo`, `New York`) or a time zone id (`Europe/London`).

**Calendar.** In `P`, paste an iCal link. In Google Calendar that is *Settings, your calendar, Integrate calendar, Secret address in iCal format*. Chrono downloads it once an hour and shows your next event under the weather. Treat the link like a password: it is stored in Chrono's settings file, masked in the field, and never displayed.

You can also drop `.ics` files into `~/.local/share/chrono/` (or `~/.local/share/chrono/calendars/`). Repeating events work for daily, weekly (with weekdays), monthly and yearly rules.

**Screensaver.** `chrono --screensaver` opens straight into idle mode and quits on the first key or real mouse movement. With hypridle:

```
listener {
    timeout = 300
    on-timeout = chrono --screensaver
}
```

## Privacy

Chrono makes network requests only for the weather and calendar features, and sends no account or identifying information:

| For | Service | What it sees |
|---|---|---|
| City from your IP | [ipwho.is](https://ipwho.is) | Your IP address |
| Chosen city | [Open-Meteo geocoding](https://open-meteo.com) | The city name you typed |
| Weather and sun times | [Open-Meteo](https://open-meteo.com) | Your city's coordinates |
| Calendar | the link you paste | Whatever that host sees |

Set a city yourself and the IP lookup never happens. Offline, the weather lines simply stay hidden.

Settings live in `~/.config/omarchy/chrono.conf`.

## Development

```sh
bin/build   # qmake6 + make, output in build/bin/chrono
bin/test    # unit tests (QtTest, offscreen)
```

The state lives in small C++ classes that QML only renders, so they are tested without a window:

| File | Does |
|---|---|
| `src/backend.*` | The time, 12/24 hour, appearance and date extras |
| `src/weather.*` | Location, readings, sun times |
| `src/timers.*` | Stopwatch, countdown, pomodoro, alarms |
| `src/zones.*` | World clocks |
| `src/agenda.*` | iCal parsing and the next event |
| `src/theme.*` | Omarchy accent, Hyprland rounding, light and dark palette |
| `src/translator.*` | Follows the Omarchy language |

## License

MIT. See [LICENSE](LICENSE). Theme watching follows Omacut and Monologue by David Heinemeier Hansson (MIT).
