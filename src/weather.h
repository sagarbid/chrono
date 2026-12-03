#pragma once

#include <QDateTime>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QObject>
#include <QSettings>
#include <QTimer>

// Where you are and how the weather is. The place comes from your IP address
// (ipwho.is) unless you set a city; the readings come from Open-Meteo. Neither
// needs an account. Offline, the weather lines simply stay hidden.
class Weather : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool available READ available NOTIFY changed)
    Q_PROPERTY(QString city READ city NOTIFY changed)
    Q_PROPERTY(QString temperature READ temperature NOTIFY changed)
    Q_PROPERTY(QString feelsLike READ feelsLike NOTIFY changed)
    Q_PROPERTY(QString high READ high NOTIFY changed)
    Q_PROPERTY(QString low READ low NOTIFY changed)
    Q_PROPERTY(QString icon READ icon NOTIFY changed)
    Q_PROPERTY(QString condition READ condition NOTIFY changed)
    Q_PROPERTY(bool fahrenheit READ fahrenheit NOTIFY changed)
    Q_PROPERTY(bool hasSun READ hasSun NOTIFY changed)
    Q_PROPERTY(QDateTime sunrise READ sunrise NOTIFY changed)
    Q_PROPERTY(QDateTime sunset READ sunset NOTIFY changed)
    Q_PROPERTY(QString sunriseText READ sunriseText NOTIFY changed)
    Q_PROPERTY(QString sunsetText READ sunsetText NOTIFY changed)
    Q_PROPERTY(bool manual READ manual NOTIFY changed)
    Q_PROPERTY(QString note READ note NOTIFY changed)

public:
    explicit Weather(const QString &settingsPath = {}, bool autoStart = true, QObject *parent = nullptr);

    bool available() const { return m_hasTemperature && !m_city.isEmpty(); }
    QString city() const { return m_city; }
    // Rounded and unit-converted, e.g. "18°". Empty until a reading arrives.
    QString temperature() const { return m_hasTemperature ? format(m_celsius) : QString(); }
    QString feelsLike() const { return m_hasFeels ? format(m_feelsCelsius) : QString(); }
    QString high() const { return m_hasRange ? format(m_highCelsius) : QString(); }
    QString low() const { return m_hasRange ? format(m_lowCelsius) : QString(); }
    QString icon() const;
    QString condition() const;
    bool fahrenheit() const { return m_fahrenheit; }
    bool hasSun() const { return m_sunrise.isValid() && m_sunset.isValid(); }
    QDateTime sunrise() const { return m_sunrise; }
    QDateTime sunset() const { return m_sunset; }
    QString sunriseText() const { return m_sunrise.isValid() ? m_sunrise.time().toString("HH:mm") : QString(); }
    QString sunsetText() const { return m_sunset.isValid() ? m_sunset.time().toString("HH:mm") : QString(); }
    bool manual() const { return m_manual; }
    QString note() const { return m_note; }

    Q_INVOKABLE void toggleUnit();
    Q_INVOKABLE void refresh();
    // Look a city up by name and use it instead of the IP-based guess.
    Q_INVOKABLE void setCity(const QString &name);
    Q_INVOKABLE void useAutomaticLocation();

    // Pure parsing, public so tests can feed canned responses.
    bool applyLocation(const QJsonObject &json);
    bool applyGeocode(const QJsonObject &json);
    bool applyWeather(const QJsonObject &json);
    static QString iconFor(int code, bool day);
    static QString describe(int code);

signals:
    void changed();

private:
    QString format(double celsius) const;
    void fetchLocation();
    void fetchTemperature();
    void get(const QUrl &url, bool (Weather::*apply)(const QJsonObject &), bool thenFetchTemperature);

    QSettings m_settings;
    QNetworkAccessManager m_net;
    QTimer m_timer;
    QString m_city;
    QString m_note;
    QDateTime m_sunrise, m_sunset;
    double m_latitude = 0;
    double m_longitude = 0;
    double m_celsius = 0, m_feelsCelsius = 0, m_highCelsius = 0, m_lowCelsius = 0;
    int m_code = 0;
    bool m_day = true;
    bool m_hasLocation = false;
    bool m_hasTemperature = false;
    bool m_hasFeels = false;
    bool m_hasRange = false;
    bool m_fahrenheit = false;
    bool m_manual = false;
};
