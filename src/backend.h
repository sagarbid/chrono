#pragma once

#include <QDateTime>
#include <QObject>
#include <QSettings>
#include <QTimer>

// The clock's state. QML only renders it, so the digits, the 12/24-hour rule
// and the saved preferences are all testable without a window.
class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString hours READ hours NOTIFY timeChanged)
    Q_PROPERTY(QString minutes READ minutes NOTIFY timeChanged)
    Q_PROPERTY(QString seconds READ seconds NOTIFY timeChanged)
    Q_PROPERTY(QString period READ period NOTIFY timeChanged)
    Q_PROPERTY(QDateTime now READ now NOTIFY timeChanged)
    Q_PROPERTY(bool use24Hour READ use24Hour NOTIFY settingsChanged)
    Q_PROPERTY(bool showSeconds READ showSeconds NOTIFY settingsChanged)
    Q_PROPERTY(QString fontFamily READ fontFamily CONSTANT)
    // 0 light, 1 dark, 2 follows the sun.
    Q_PROPERTY(int appearance READ appearance NOTIFY settingsChanged)
    // 0 nothing, 1 week and day of year, 2 Islamic (Hijri) date.
    Q_PROPERTY(int dateExtra READ dateExtra NOTIFY settingsChanged)
    Q_PROPERTY(QString extraText READ extraText NOTIFY timeChanged)
    Q_PROPERTY(bool screensaver READ screensaver CONSTANT)

public:
    // An empty path uses the user's own settings; tests pass a temp file.
    explicit Backend(const QString &settingsPath = {}, QObject *parent = nullptr);

    QString hours() const;
    QString minutes() const { return pad(m_now.time().minute()); }
    QString seconds() const { return pad(m_now.time().second()); }
    QString period() const { return m_now.time().hour() < 12 ? "AM" : "PM"; }
    QDateTime now() const { return m_now; }
    bool use24Hour() const { return m_use24Hour; }
    bool showSeconds() const { return m_showSeconds; }
    QString fontFamily() const { return m_fontFamily; }
    int appearance() const { return m_appearance; }
    int dateExtra() const { return m_dateExtra; }
    QString extraText() const;
    bool screensaver() const { return m_screensaver; }
    void setScreensaver(bool on) { m_screensaver = on; }

    Q_INVOKABLE void toggleHourFormat();
    Q_INVOKABLE void toggleSeconds();
    Q_INVOKABLE void cycleAppearance();
    Q_INVOKABLE void cycleDateExtra();
    // Public so tests can pin the time instead of waiting for the clock.
    void setTime(const QDateTime &time);

signals:
    void timeChanged();
    void settingsChanged();

private:
    static QString pad(int value) { return QString("%1").arg(value, 2, 10, QChar('0')); }
    void tick();
    void save() const;

    QSettings m_settings;
    QDateTime m_now;
    QTimer m_timer;
    bool m_use24Hour = true;
    bool m_showSeconds = true;
    int m_appearance = 0;
    int m_dateExtra = 0;
    bool m_screensaver = false;
    QString m_fontFamily;
};
