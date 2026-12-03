#pragma once

#include <QDateTime>
#include <QNetworkAccessManager>
#include <QObject>
#include <QSettings>
#include <QTimer>

// The next thing on your calendar, read from iCalendar (.ics) files. Point it
// at a calendar link (Google Calendar's "secret address in iCal format" works)
// or drop .ics files into ~/.local/share/chrono/.
class Agenda : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool available READ available NOTIFY changed)
    Q_PROPERTY(QString next READ next NOTIFY changed)
    Q_PROPERTY(bool linked READ linked NOTIFY changed)

public:
    struct Event {
        QDateTime start;
        bool allDay = false;
        QString title;
    };

    explicit Agenda(const QString &settingsPath = {}, const QString &dataDirectory = {}, bool autoStart = true,
                    QObject *parent = nullptr);

    bool available() const { return !m_next.isEmpty(); }
    QString next() const { return m_next; }
    bool linked() const { return !m_url.isEmpty(); }

    // Keep the link private: it is only ever stored and fetched, never shown.
    Q_INVOKABLE void setUrl(const QString &url);
    // Match the clock's 12/24-hour choice.
    void setUse24Hour(bool on) { if (on != m_use24Hour) { m_use24Hour = on; m_dirty = true; } }
    // Call once a second; it only does work when the minute changes.
    void tick(const QDateTime &now);

    // Events starting between `from` and `to` (all-day events count for their day).
    static QList<Event> parse(const QByteArray &ics, const QDateTime &from, const QDateTime &to);
    static QString describe(const QList<Event> &events, const QDateTime &now, bool use24Hour = true);

signals:
    void changed();

private:
    void update(const QDateTime &now);
    void download();
    QStringList files() const;

    QSettings m_settings;
    QString m_dataDirectory;
    QString m_url;
    QString m_next;
    QNetworkAccessManager m_net;
    QTimer m_refetch;
    QDateTime m_lastUpdate;
    bool m_dirty = true;
    bool m_use24Hour = true;
};
