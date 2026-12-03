#include "weather.h"

#include <QJsonArray>
#include <QTimeZone>
#include <QJsonDocument>
#include <QLocale>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>
#include <QUrlQuery>
#include <cmath>

Weather::Weather(const QString &settingsPath, bool autoStart, QObject *parent)
    : QObject(parent),
      m_settings(settingsPath.isEmpty() ? QSettings("omarchy", "chrono") : QSettings(settingsPath, QSettings::IniFormat)) {
    // Default to Fahrenheit only where people actually use it.
    const bool usesFahrenheit = QLocale::system().measurementSystem() == QLocale::ImperialUSSystem;
    m_fahrenheit = m_settings.value("fahrenheit", usesFahrenheit).toBool();

    if (m_settings.contains("manualLatitude")) {
        m_city = m_settings.value("manualCity").toString();
        m_latitude = m_settings.value("manualLatitude").toDouble();
        m_longitude = m_settings.value("manualLongitude").toDouble();
        m_hasLocation = true;
        m_manual = true;
    }

    // Weather barely changes minute to minute; every 15 minutes is plenty.
    m_timer.setInterval(15 * 60 * 1000);
    connect(&m_timer, &QTimer::timeout, this, &Weather::refresh);
    if (autoStart) {
        m_timer.start();
        refresh();
    }
}

QString Weather::format(double celsius) const {
    const double value = m_fahrenheit ? celsius * 9 / 5 + 32 : celsius;
    int rounded = int(std::lround(value));
    return QString::number(rounded) + QChar(0x00B0) + (m_fahrenheit ? "F" : "C");
}

QString Weather::iconFor(int code, bool day) {
    if (code <= 1)
        return day ? QString::fromUtf8("☀️") : QString::fromUtf8("🌙");
    if (code == 2)
        return QString::fromUtf8("⛅");
    if (code == 3)
        return QString::fromUtf8("☁️");
    if (code == 45 || code == 48)
        return QString::fromUtf8("🌫️");
    if (code >= 51 && code <= 57)
        return QString::fromUtf8("🌦️");
    if ((code >= 61 && code <= 67) || (code >= 80 && code <= 82))
        return QString::fromUtf8("🌧️");
    if ((code >= 71 && code <= 77) || code == 85 || code == 86)
        return QString::fromUtf8("❄️");
    if (code >= 95)
        return QString::fromUtf8("⛈️");
    return QString::fromUtf8("🌡️");
}

QString Weather::describe(int code) {
    if (code == 0) return tr("Clear");
    if (code == 1) return tr("Mostly clear");
    if (code == 2) return tr("Partly cloudy");
    if (code == 3) return tr("Overcast");
    if (code == 45 || code == 48) return tr("Fog");
    if (code >= 51 && code <= 57) return tr("Drizzle");
    if (code >= 61 && code <= 67) return tr("Rain");
    if (code >= 71 && code <= 77) return tr("Snow");
    if (code >= 80 && code <= 82) return tr("Showers");
    if (code == 85 || code == 86) return tr("Snow showers");
    if (code >= 95) return tr("Thunderstorm");
    return {};
}

QString Weather::icon() const { return m_hasTemperature ? iconFor(m_code, m_day) : QString(); }
QString Weather::condition() const { return m_hasTemperature ? describe(m_code) : QString(); }

void Weather::toggleUnit() {
    m_fahrenheit = !m_fahrenheit;
    m_settings.setValue("fahrenheit", m_fahrenheit);
    m_settings.sync();
    emit changed();
}

void Weather::refresh() {
    if (m_hasLocation)
        fetchTemperature();
    else
        fetchLocation();
}

void Weather::setCity(const QString &name) {
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty())
        return;
    QUrl url("https://geocoding-api.open-meteo.com/v1/search");
    QUrlQuery query;
    query.addQueryItem("name", trimmed);
    query.addQueryItem("count", "1");
    url.setQuery(query);
    get(url, &Weather::applyGeocode, true);
}

void Weather::useAutomaticLocation() {
    m_settings.remove("manualCity");
    m_settings.remove("manualLatitude");
    m_settings.remove("manualLongitude");
    m_settings.sync();
    m_manual = false;
    m_hasLocation = false;
    m_note.clear();
    emit changed();
    fetchLocation();
}

void Weather::fetchLocation() {
    get(QUrl("https://ipwho.is/?fields=success,city,latitude,longitude"), &Weather::applyLocation, true);
}

void Weather::fetchTemperature() {
    QUrl url("https://api.open-meteo.com/v1/forecast");
    QUrlQuery query;
    query.addQueryItem("latitude", QString::number(m_latitude, 'f', 3));
    query.addQueryItem("longitude", QString::number(m_longitude, 'f', 3));
    query.addQueryItem("current", "temperature_2m,apparent_temperature,weather_code,is_day");
    query.addQueryItem("daily", "temperature_2m_max,temperature_2m_min,sunrise,sunset");
    query.addQueryItem("timezone", "auto");
    query.addQueryItem("forecast_days", "1");
    url.setQuery(query);
    get(url, &Weather::applyWeather, false);
}

void Weather::get(const QUrl &url, bool (Weather::*apply)(const QJsonObject &), bool thenFetchTemperature) {
    QNetworkRequest request(url);
    request.setTransferTimeout(10000);
    QNetworkReply *reply = m_net.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, apply, thenFetchTemperature] {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            // Stay quiet and try again on the next refresh; only a city lookup needs to say so.
            if (apply == &Weather::applyGeocode) {
                m_note = tr("Couldn't reach the weather service");
                emit changed();
            }
            return;
        }
        const QJsonObject json = QJsonDocument::fromJson(reply->readAll()).object();
        if ((this->*apply)(json) && thenFetchTemperature)
            fetchTemperature();
    });
}

bool Weather::applyLocation(const QJsonObject &json) {
    if (m_manual) // a chosen city wins over a late IP answer
        return false;
    if (!json.value("success").toBool(false) || !json.contains("latitude") || !json.contains("longitude"))
        return false;
    m_city = json.value("city").toString();
    m_latitude = json.value("latitude").toDouble();
    m_longitude = json.value("longitude").toDouble();
    m_hasLocation = true;
    emit changed();
    return true;
}

bool Weather::applyGeocode(const QJsonObject &json) {
    const QJsonArray results = json.value("results").toArray();
    if (results.isEmpty()) {
        m_note = tr("City not found");
        emit changed();
        return false;
    }
    const QJsonObject place = results.first().toObject();
    m_city = place.value("name").toString();
    m_latitude = place.value("latitude").toDouble();
    m_longitude = place.value("longitude").toDouble();
    m_hasLocation = true;
    m_manual = true;
    m_hasTemperature = false;
    m_note.clear();
    m_settings.setValue("manualCity", m_city);
    m_settings.setValue("manualLatitude", m_latitude);
    m_settings.setValue("manualLongitude", m_longitude);
    m_settings.sync();
    emit changed();
    return true;
}

bool Weather::applyWeather(const QJsonObject &json) {
    const QJsonObject current = json.value("current").toObject();
    const QJsonValue value = current.value("temperature_2m");
    if (!value.isDouble())
        return false;
    m_celsius = value.toDouble();
    m_hasTemperature = true;
    m_hasFeels = current.value("apparent_temperature").isDouble();
    m_feelsCelsius = current.value("apparent_temperature").toDouble();
    m_code = current.value("weather_code").toInt(0);
    m_day = current.value("is_day").toInt(1) != 0;

    // Open-Meteo gives sun times as local wall-clock text for the place; the
    // offset turns them into real instants so they compare correctly with now.
    const QJsonObject daily = json.value("daily").toObject();
    const auto first = [&](const char *key) { return daily.value(key).toArray().first(); };
    m_hasRange = first("temperature_2m_max").isDouble() && first("temperature_2m_min").isDouble();
    m_highCelsius = first("temperature_2m_max").toDouble();
    m_lowCelsius = first("temperature_2m_min").toDouble();
    const int offset = json.value("utc_offset_seconds").toInt(0);
    const auto instant = [&](const QJsonValue &text) {
        QDateTime t = QDateTime::fromString(text.toString(), "yyyy-MM-dd'T'HH:mm");
        if (!t.isValid())
            return QDateTime();
        t.setTimeZone(QTimeZone::fromSecondsAheadOfUtc(offset));
        return t;
    };
    m_sunrise = instant(first("sunrise"));
    m_sunset = instant(first("sunset"));
    emit changed();
    return true;
}
