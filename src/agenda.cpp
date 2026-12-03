#include "agenda.h"

#include <QDir>
#include <QFile>
#include <QLocale>
#include <QNetworkReply>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>
#include <QTimeZone>
#include <QUrl>
#include <algorithm>

namespace {

struct Property {
    QString name;
    QMap<QString, QString> params;
    QString value;
};

QString unescape(QString text) {
    text.replace("\\n", " ").replace("\\N", " ").replace("\\,", ",").replace("\\;", ";").replace("\\\\", "\\");
    return text;
}

bool parseProperty(const QString &line, Property *out) {
    const int colon = line.indexOf(':');
    if (colon < 0)
        return false;
    const QStringList head = line.left(colon).split(';');
    out->name = head.first().toUpper();
    out->params.clear();
    for (int i = 1; i < head.size(); ++i) {
        const int eq = head[i].indexOf('=');
        if (eq > 0)
            out->params.insert(head[i].left(eq).toUpper(), head[i].mid(eq + 1));
    }
    out->value = line.mid(colon + 1);
    return true;
}

QDateTime parseWhen(const Property &p, bool *allDay) {
    const QString v = p.value.trimmed();
    *allDay = p.params.value("VALUE") == "DATE" || v.size() == 8;
    if (*allDay)
        return QDateTime(QDate::fromString(v.left(8), "yyyyMMdd"), QTime(0, 0));
    QDateTime t = QDateTime::fromString(v.left(15), "yyyyMMdd'T'HHmmss");
    if (v.endsWith('Z')) {
        t.setTimeZone(QTimeZone::utc());
        return t.toLocalTime();
    }
    if (p.params.contains("TZID")) {
        const QTimeZone zone(p.params.value("TZID").toUtf8());
        if (zone.isValid()) {
            t.setTimeZone(zone);
            return t.toLocalTime();
        }
    }
    return t; // floating time: already local
}

QMap<QString, QString> parseRule(const QString &rule) {
    QMap<QString, QString> parts;
    for (const QString &item : rule.split(';')) {
        const int eq = item.indexOf('=');
        if (eq > 0)
            parts.insert(item.left(eq).toUpper(), item.mid(eq + 1));
    }
    return parts;
}

int weekdayFromCode(const QString &code) {
    static const QStringList codes{"MO", "TU", "WE", "TH", "FR", "SA", "SU"};
    return codes.indexOf(code.right(2).toUpper()) + 1; // Qt: Monday = 1
}

// Does a repeating event land on `day`? Handles the usual daily, weekly (with
// weekdays), monthly and yearly rules; fancier ones such as "second Tuesday"
// fall back to the plain day-of-month.
bool occursOn(const QDate &day, const QDateTime &start, const QMap<QString, QString> &rule, const QSet<QDate> &skipped) {
    if (day < start.date() || skipped.contains(day))
        return false;
    if (rule.contains("UNTIL")) {
        const QDate until = QDate::fromString(rule.value("UNTIL").left(8), "yyyyMMdd");
        if (until.isValid() && day > until)
            return false;
    }
    const int interval = qMax(1, rule.value("INTERVAL", "1").toInt());
    const QString freq = rule.value("FREQ").toUpper();
    const QDate first = start.date();
    if (freq == "DAILY")
        return first.daysTo(day) % interval == 0;
    if (freq == "WEEKLY") {
        const QDate firstMonday = first.addDays(-(first.dayOfWeek() - 1));
        const QDate dayMonday = day.addDays(-(day.dayOfWeek() - 1));
        if ((firstMonday.daysTo(dayMonday) / 7) % interval != 0)
            return false;
        if (!rule.contains("BYDAY"))
            return day.dayOfWeek() == first.dayOfWeek();
        for (const QString &code : rule.value("BYDAY").split(','))
            if (weekdayFromCode(code) == day.dayOfWeek())
                return true;
        return false;
    }
    if (freq == "MONTHLY") {
        const int months = (day.year() - first.year()) * 12 + day.month() - first.month();
        return day.day() == first.day() && months % interval == 0;
    }
    if (freq == "YEARLY")
        return day.month() == first.month() && day.day() == first.day() && (day.year() - first.year()) % interval == 0;
    return false;
}

} // namespace

QList<Agenda::Event> Agenda::parse(const QByteArray &ics, const QDateTime &from, const QDateTime &to) {
    // Long lines are folded onto continuation lines that start with a space or tab.
    QString text = QString::fromUtf8(ics);
    text.replace("\r\n", "\n").replace(QRegularExpression("\n[ \t]"), "");
    const QStringList lines = text.split('\n');

    QList<Event> events;
    bool inEvent = false;
    QString title;
    Property startProp;
    bool hasStart = false;
    QString rule;
    QSet<QDate> skipped;
    bool cancelled = false;

    for (const QString &line : lines) {
        if (line.startsWith("BEGIN:VEVENT")) {
            inEvent = true;
            title.clear();
            hasStart = false;
            rule.clear();
            skipped.clear();
            cancelled = false;
            continue;
        }
        if (line.startsWith("END:VEVENT")) {
            inEvent = false;
            if (!hasStart || cancelled)
                continue;
            bool allDay = false;
            const QDateTime start = parseWhen(startProp, &allDay);
            if (!start.isValid())
                continue;
            const auto add = [&](const QDate &day) {
                Event e;
                e.allDay = allDay;
                e.title = title;
                e.start = allDay ? QDateTime(day, QTime(0, 0)) : QDateTime(day, start.time());
                if (allDay ? (day >= from.date() && day <= to.date()) : (e.start >= from && e.start <= to))
                    events.append(e);
            };
            if (rule.isEmpty()) {
                add(start.date());
            } else {
                const QMap<QString, QString> parsed = parseRule(rule);
                for (QDate day = from.date().addDays(-1); day <= to.date(); day = day.addDays(1))
                    if (occursOn(day, start, parsed, skipped))
                        add(day);
            }
            continue;
        }
        if (!inEvent)
            continue;
        Property p;
        if (!parseProperty(line, &p))
            continue;
        if (p.name == "SUMMARY")
            title = unescape(p.value);
        else if (p.name == "DTSTART") {
            startProp = p;
            hasStart = true;
        } else if (p.name == "RRULE")
            rule = p.value;
        else if (p.name == "EXDATE") {
            for (const QString &item : p.value.split(','))
                skipped.insert(QDate::fromString(item.left(8), "yyyyMMdd"));
        } else if (p.name == "STATUS" && p.value.trimmed().toUpper() == "CANCELLED")
            cancelled = true;
    }
    std::sort(events.begin(), events.end(), [](const Event &a, const Event &b) { return a.start < b.start; });
    return events;
}

QString Agenda::describe(const QList<Event> &events, const QDateTime &now, bool use24Hour) {
    // The next timed event is the useful one; an all-day event only fills a quiet day.
    for (const Event &e : events) {
        if (e.allDay || e.start < now)
            continue;
        const QString time = e.start.time().toString(use24Hour ? "HH:mm" : "h:mm AP");
        const bool today = e.start.date() == now.date();
        const QString when = today ? time : QLocale().toString(e.start.date(), "ddd") + " " + time;
        return when + "  ·  " + e.title;
    }
    for (const Event &e : events)
        if (e.allDay && e.start.date() == now.date())
            return e.title;
    return {};
}

Agenda::Agenda(const QString &settingsPath, const QString &dataDirectory, bool autoStart, QObject *parent)
    : QObject(parent),
      m_settings(settingsPath.isEmpty() ? QSettings("omarchy", "chrono") : QSettings(settingsPath, QSettings::IniFormat)),
      m_dataDirectory(dataDirectory.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/chrono"
                                              : dataDirectory),
      m_url(m_settings.value("calendarUrl").toString()) {
    m_refetch.setInterval(60 * 60 * 1000);
    connect(&m_refetch, &QTimer::timeout, this, &Agenda::download);
    if (autoStart && !m_url.isEmpty()) {
        m_refetch.start();
        download();
    }
}

QStringList Agenda::files() const {
    QStringList found;
    const QDir dir(m_dataDirectory);
    for (const QString &name : dir.entryList({"*.ics"}, QDir::Files))
        found << dir.filePath(name);
    const QDir more(m_dataDirectory + "/calendars");
    for (const QString &name : more.entryList({"*.ics"}, QDir::Files))
        found << more.filePath(name);
    return found;
}

void Agenda::setUrl(const QString &url) {
    QString cleaned = url.trimmed();
    if (cleaned.startsWith("webcal://", Qt::CaseInsensitive))
        cleaned = "https://" + cleaned.mid(9);
    if (!cleaned.isEmpty() && !cleaned.startsWith("https://") && !cleaned.startsWith("http://"))
        return;
    m_url = cleaned;
    m_settings.setValue("calendarUrl", m_url);
    m_settings.sync();
    if (m_url.isEmpty()) {
        m_refetch.stop();
        QFile::remove(m_dataDirectory + "/calendar.ics");
        m_dirty = true;
    } else {
        m_refetch.start();
        download();
    }
    emit changed();
}

void Agenda::download() {
    QNetworkRequest request{QUrl(m_url)};
    request.setTransferTimeout(20000);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    QNetworkReply *reply = m_net.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError)
            return;
        const QByteArray body = reply->readAll();
        if (!body.contains("BEGIN:VCALENDAR"))
            return;
        QDir().mkpath(m_dataDirectory);
        QFile file(m_dataDirectory + "/calendar.ics");
        if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            file.write(body);
            m_dirty = true;
        }
    });
}

void Agenda::tick(const QDateTime &now) {
    // Reading files every second would be wasteful; once a minute is enough.
    if (!m_dirty && m_lastUpdate.isValid() && m_lastUpdate.secsTo(now) < 60 && m_lastUpdate.time().minute() == now.time().minute())
        return;
    update(now);
}

void Agenda::update(const QDateTime &now) {
    m_lastUpdate = now;
    m_dirty = false;
    QList<Event> all;
    for (const QString &path : files()) {
        QFile file(path);
        if (file.open(QIODevice::ReadOnly))
            all += parse(file.readAll(), now, now.addSecs(36 * 3600));
    }
    std::sort(all.begin(), all.end(), [](const Event &a, const Event &b) { return a.start < b.start; });
    const QString next = describe(all, now, m_use24Hour);
    if (next != m_next) {
        m_next = next;
        emit changed();
    }
}
