#pragma once

#include <QDateTime>
#include <QObject>
#include <QSettings>
#include <QStringList>
#include <QVariantList>

// A few extra clocks for other cities, saved between runs.
class Zones : public QObject {
    Q_OBJECT
    Q_PROPERTY(QStringList ids READ ids NOTIFY changed)

public:
    static constexpr int MaxZones = 4;

    explicit Zones(const QString &settingsPath = {}, QObject *parent = nullptr);

    QStringList ids() const { return m_ids; }

    // Adds the zone that best matches "tokyo", "new york" or "Asia/Tokyo".
    Q_INVOKABLE bool add(const QString &query);
    Q_INVOKABLE void remove(const QString &id);
    Q_INVOKABLE QString label(const QString &id) const { return cityName(id); }
    // One {label, time, delta} per zone. `ids` is unused; passing it lets QML
    // bindings re-run when the list changes.
    Q_INVOKABLE QVariantList entries(const QDateTime &now, bool use24Hour, const QStringList &ids) const;

    static QString resolve(const QString &query);
    static QString cityName(const QString &id);

signals:
    void changed();

private:
    QSettings m_settings;
    QStringList m_ids;
};
