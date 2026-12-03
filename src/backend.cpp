#include "backend.h"

#include <QCalendar>
#include <QFontDatabase>
#include <QLocale>

Backend::Backend(const QString &settingsPath, QObject *parent)
    : QObject(parent),
      m_settings(settingsPath.isEmpty() ? QSettings("omarchy", "chrono") : QSettings(settingsPath, QSettings::IniFormat)) {
    m_use24Hour = m_settings.value("use24Hour", true).toBool();
    m_showSeconds = m_settings.value("showSeconds", true).toBool();
    m_appearance = qBound(0, m_settings.value("appearance", 0).toInt(), 2);
    m_dateExtra = qBound(0, m_settings.value("dateExtra", 0).toInt(), 2);

    // Qt Quick can't take a font fallback list, so pick the first installed
    // family that suits a clock: SF Pro if present, then Inter, then Noto Sans.
    const QStringList installed = QFontDatabase::families();
    for (const QString &family : {"SF Pro Display", "Inter", "Noto Sans"})
        if (installed.contains(family)) {
            m_fontFamily = family;
            break;
        }

    // Fire just after each second begins, so the digits change on the beat
    // instead of drifting against the real clock.
    m_timer.setSingleShot(true);
    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, &Backend::tick);
    m_now = QDateTime::currentDateTime();
    m_timer.start(1000 - m_now.time().msec() + 5);
}

QString Backend::hours() const {
    int hour = m_now.time().hour();
    if (!m_use24Hour) {
        hour %= 12;
        if (hour == 0)
            hour = 12;
    }
    return pad(hour);
}

void Backend::tick() {
    setTime(QDateTime::currentDateTime());
    m_timer.start(1000 - m_now.time().msec() + 5);
}

void Backend::setTime(const QDateTime &time) {
    m_now = time;
    emit timeChanged();
}

void Backend::toggleHourFormat() {
    m_use24Hour = !m_use24Hour;
    save();
    emit settingsChanged();
    emit timeChanged();
}

void Backend::toggleSeconds() {
    m_showSeconds = !m_showSeconds;
    save();
    emit settingsChanged();
}

void Backend::cycleAppearance() {
    m_appearance = (m_appearance + 1) % 3;
    save();
    emit settingsChanged();
}

void Backend::cycleDateExtra() {
    m_dateExtra = (m_dateExtra + 1) % 3;
    save();
    emit settingsChanged();
    emit timeChanged();
}

QString Backend::extraText() const {
    const QDate date = m_now.date();
    if (m_dateExtra == 1)
        return tr("Week %1 · Day %2").arg(date.weekNumber()).arg(date.dayOfYear());
    if (m_dateExtra == 2) {
        // The civil (tabular) Islamic calendar; the moon-sighted date can differ by a day.
        const QCalendar hijri(QCalendar::System::IslamicCivil);
        const auto parts = hijri.partsFromDate(date);
        if (!parts.isValid())
            return {};
        return QString("%1 %2 %3").arg(parts.day).arg(hijri.monthName(QLocale(), parts.month, parts.year)).arg(parts.year);
    }
    return {};
}

void Backend::save() const {
    QSettings &settings = const_cast<QSettings &>(m_settings);
    settings.setValue("use24Hour", m_use24Hour);
    settings.setValue("showSeconds", m_showSeconds);
    settings.setValue("appearance", m_appearance);
    settings.setValue("dateExtra", m_dateExtra);
    settings.sync();
}
