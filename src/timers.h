#pragma once

#include <QObject>
#include <QSettings>
#include <QStringList>
#include <functional>

// Stopwatch, countdown, pomodoro and daily alarms. Everything advances from
// tick(), which the app calls once a second, so there is no timer of its own.
class Timers : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString mode READ mode NOTIFY changed)
    Q_PROPERTY(bool active READ active NOTIFY changed)
    Q_PROPERTY(bool running READ running NOTIFY changed)
    Q_PROPERTY(QString display READ display NOTIFY changed)
    Q_PROPERTY(QString label READ label NOTIFY changed)
    Q_PROPERTY(double progress READ progress NOTIFY changed)
    Q_PROPERTY(QStringList alarms READ alarms NOTIFY alarmsChanged)

public:
    enum class Mode { Idle, Stopwatch, Countdown, Pomodoro };
    enum class Phase { Focus, ShortBreak, LongBreak };

    explicit Timers(const QString &settingsPath = {}, QObject *parent = nullptr);

    QString mode() const;
    bool active() const { return m_mode != Mode::Idle; }
    bool running() const { return m_running; }
    QString display() const;
    QString label() const;
    double progress() const;
    QStringList alarms() const { return m_alarms; }

    Q_INVOKABLE void startStopwatch();
    Q_INVOKABLE void startCountdown(int minutes);
    Q_INVOKABLE void startPomodoro();
    Q_INVOKABLE void toggle();
    Q_INVOKABLE void reset();
    Q_INVOKABLE bool addAlarm(const QString &text);
    Q_INVOKABLE void removeAlarm(const QString &text);

    void tick();

    // Tests drive time and capture notifications instead of using the real ones.
    void setClock(std::function<qint64()> clock) { m_clock = std::move(clock); }
    void setNotifier(std::function<void(const QString &, const QString &)> notifier) { m_notifier = std::move(notifier); }

    static QString formatDuration(qint64 seconds);

signals:
    void changed();
    void alarmsChanged();

private:
    qint64 now() const;
    qint64 remainingMs() const;
    qint64 elapsedMs() const;
    void begin(Mode mode, qint64 durationMs);
    void startPhase(Phase phase);
    void notify(const QString &title, const QString &body);
    void checkAlarms();

    QSettings m_settings;
    Mode m_mode = Mode::Idle;
    Phase m_phase = Phase::Focus;
    bool m_running = false;
    qint64 m_startMs = 0;      // stopwatch: when the current run began
    qint64 m_accumulatedMs = 0; // stopwatch: time from earlier runs
    qint64 m_endMs = 0;        // countdown/pomodoro: deadline while running
    qint64 m_leftMs = 0;       // countdown/pomodoro: time left while paused
    qint64 m_totalMs = 0;
    int m_focusDone = 0;
    QStringList m_alarms;
    QString m_lastFired;
    std::function<qint64()> m_clock;
    std::function<void(const QString &, const QString &)> m_notifier;
};
