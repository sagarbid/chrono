#include "timers.h"

#include <QDateTime>
#include <QFile>
#include <QProcess>
#include <QTime>

namespace {
constexpr qint64 Minute = 60 * 1000;
constexpr qint64 FocusMs = 25 * Minute;
constexpr qint64 ShortBreakMs = 5 * Minute;
constexpr qint64 LongBreakMs = 15 * Minute;
constexpr int FocusBeforeLongBreak = 4;
}

Timers::Timers(const QString &settingsPath, QObject *parent)
    : QObject(parent),
      m_settings(settingsPath.isEmpty() ? QSettings("omarchy", "chrono") : QSettings(settingsPath, QSettings::IniFormat)) {
    m_alarms = m_settings.value("alarms").toStringList();
    m_alarms.removeIf([](const QString &a) { return !QTime::fromString(a, "HH:mm").isValid(); });
}

qint64 Timers::now() const { return m_clock ? m_clock() : QDateTime::currentMSecsSinceEpoch(); }

QString Timers::mode() const {
    switch (m_mode) {
    case Mode::Stopwatch: return "stopwatch";
    case Mode::Countdown: return "countdown";
    case Mode::Pomodoro: return "pomodoro";
    default: return "idle";
    }
}

qint64 Timers::remainingMs() const {
    return m_running ? qMax<qint64>(0, m_endMs - now()) : m_leftMs;
}

qint64 Timers::elapsedMs() const {
    return m_accumulatedMs + (m_running ? now() - m_startMs : 0);
}

QString Timers::formatDuration(qint64 seconds) {
    const qint64 h = seconds / 3600, m = (seconds / 60) % 60, s = seconds % 60;
    const auto two = [](qint64 v) { return QString("%1").arg(v, 2, 10, QChar('0')); };
    return h > 0 ? QString("%1:%2:%3").arg(h).arg(two(m)).arg(two(s)) : QString("%1:%2").arg(two(m)).arg(two(s));
}

QString Timers::display() const {
    switch (m_mode) {
    case Mode::Stopwatch: return formatDuration(elapsedMs() / 1000);
    case Mode::Countdown:
    case Mode::Pomodoro: return formatDuration((remainingMs() + 999) / 1000);
    default: return {};
    }
}

QString Timers::label() const {
    switch (m_mode) {
    case Mode::Stopwatch: return tr("Stopwatch");
    case Mode::Countdown: return tr("Timer");
    case Mode::Pomodoro:
        return m_phase == Phase::Focus ? tr("Focus") : tr("Break");
    default: return {};
    }
}

double Timers::progress() const {
    if ((m_mode != Mode::Countdown && m_mode != Mode::Pomodoro) || m_totalMs <= 0)
        return 0;
    return 1.0 - double(remainingMs()) / double(m_totalMs);
}

void Timers::begin(Mode mode, qint64 durationMs) {
    m_mode = mode;
    m_running = true;
    m_totalMs = durationMs;
    m_endMs = now() + durationMs;
    m_leftMs = durationMs;
    emit changed();
}

void Timers::startStopwatch() {
    m_mode = Mode::Stopwatch;
    m_running = true;
    m_accumulatedMs = 0;
    m_startMs = now();
    emit changed();
}

void Timers::startCountdown(int minutes) {
    if (minutes > 0)
        begin(Mode::Countdown, minutes * Minute);
}

void Timers::startPhase(Phase phase) {
    m_phase = phase;
    begin(Mode::Pomodoro, phase == Phase::Focus ? FocusMs : phase == Phase::ShortBreak ? ShortBreakMs : LongBreakMs);
}

void Timers::startPomodoro() {
    m_focusDone = 0;
    startPhase(Phase::Focus);
}

void Timers::toggle() {
    if (m_mode == Mode::Idle)
        return;
    if (m_mode == Mode::Stopwatch) {
        if (m_running)
            m_accumulatedMs += now() - m_startMs;
        else
            m_startMs = now();
    } else if (m_running) {
        m_leftMs = remainingMs();
    } else {
        m_endMs = now() + m_leftMs;
    }
    m_running = !m_running;
    emit changed();
}

void Timers::reset() {
    m_mode = Mode::Idle;
    m_running = false;
    m_accumulatedMs = 0;
    emit changed();
}

void Timers::tick() {
    if (m_running && (m_mode == Mode::Countdown || m_mode == Mode::Pomodoro) && now() >= m_endMs) {
        if (m_mode == Mode::Countdown) {
            notify(tr("Timer finished"), tr("Your countdown is done."));
            reset();
        } else if (m_phase == Phase::Focus) {
            const bool longBreak = ++m_focusDone % FocusBeforeLongBreak == 0;
            notify(tr("Focus session done"), longBreak ? tr("Take a long break.") : tr("Take a short break."));
            startPhase(longBreak ? Phase::LongBreak : Phase::ShortBreak);
        } else {
            notify(tr("Break over"), tr("Time to focus."));
            startPhase(Phase::Focus);
        }
    }
    checkAlarms();
    if (m_mode != Mode::Idle)
        emit changed();
}

bool Timers::addAlarm(const QString &text) {
    QTime time = QTime::fromString(text.trimmed(), "H:mm");
    if (!time.isValid())
        time = QTime::fromString(text.trimmed(), "HH:mm");
    if (!time.isValid())
        return false;
    const QString normalized = time.toString("HH:mm");
    if (m_alarms.contains(normalized))
        return false;
    m_alarms << normalized;
    m_alarms.sort();
    m_settings.setValue("alarms", m_alarms);
    m_settings.sync();
    emit alarmsChanged();
    return true;
}

void Timers::removeAlarm(const QString &text) {
    if (m_alarms.removeAll(text) == 0)
        return;
    m_settings.setValue("alarms", m_alarms);
    m_settings.sync();
    emit alarmsChanged();
}

// Alarms repeat every day; each fires once per day even though tick() runs every second.
void Timers::checkAlarms() {
    const QDateTime time = QDateTime::fromMSecsSinceEpoch(now());
    const QString clock = time.toString("HH:mm");
    if (!m_alarms.contains(clock))
        return;
    const QString key = time.toString("yyyy-MM-dd ") + clock;
    if (key == m_lastFired)
        return;
    m_lastFired = key;
    notify(tr("Alarm"), clock);
}

void Timers::notify(const QString &title, const QString &body) {
    if (m_notifier) {
        m_notifier(title, body);
        return;
    }
    QProcess::startDetached("notify-send", {"-a", "Chrono", "-u", "critical", "-i", "chrono", title, body});
    const QString sound = "/usr/share/sounds/freedesktop/stereo/alarm-clock-elapsed.oga";
    if (QFile::exists(sound))
        QProcess::startDetached("paplay", {sound});
}
