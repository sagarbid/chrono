#include "zones.h"

#include <QTimeZone>

Zones::Zones(const QString &settingsPath, QObject *parent)
    : QObject(parent),
      m_settings(settingsPath.isEmpty() ? QSettings("omarchy", "chrono") : QSettings(settingsPath, QSettings::IniFormat)) {
    for (const QString &id : m_settings.value("zones").toStringList())
        if (QTimeZone(id.toUtf8()).isValid())
            m_ids << id;
}

QString Zones::cityName(const QString &id) {
    return id.section('/', -1).replace('_', ' ');
}

QString Zones::resolve(const QString &query) {
    const QString wanted = query.trimmed().toLower().replace(' ', '_');
    if (wanted.isEmpty())
        return {};
    QStringList ids;
    for (const QByteArray &raw : QTimeZone::availableTimeZoneIds())
        ids << QString::fromUtf8(raw);
    ids.sort();
    // Best match first: the whole id, then the city part exactly, then by prefix, then anywhere.
    for (const QString &id : ids)
        if (id.toLower() == wanted)
            return id;
    for (const QString &id : ids)
        if (id.contains('/') && id.section('/', -1).toLower() == wanted)
            return id;
    for (const QString &id : ids)
        if (id.contains('/') && id.section('/', -1).toLower().startsWith(wanted))
            return id;
    for (const QString &id : ids)
        if (id.contains('/') && id.toLower().contains(wanted))
            return id;
    return {};
}

bool Zones::add(const QString &query) {
    const QString id = resolve(query);
    if (id.isEmpty() || m_ids.contains(id) || m_ids.size() >= MaxZones)
        return false;
    m_ids << id;
    m_settings.setValue("zones", m_ids);
    m_settings.sync();
    emit changed();
    return true;
}

void Zones::remove(const QString &id) {
    if (m_ids.removeAll(id) == 0)
        return;
    m_settings.setValue("zones", m_ids);
    m_settings.sync();
    emit changed();
}

QVariantList Zones::entries(const QDateTime &now, bool use24Hour, const QStringList &) const {
    QVariantList list;
    for (const QString &id : m_ids) {
        const QDateTime there = now.toTimeZone(QTimeZone(id.toUtf8()));
        list.append(QVariantMap{
            {"label", cityName(id)},
            {"time", there.time().toString(use24Hour ? "HH:mm" : "h:mm AP")},
            {"delta", now.date().daysTo(there.date())},
        });
    }
    return list;
}
