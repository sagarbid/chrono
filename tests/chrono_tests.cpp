#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include "backend.h"
#include "theme.h"
#include "translator.h"
#include "agenda.h"
#include "timers.h"
#include "weather.h"
#include "zones.h"

class ChronoTests : public QObject {
    Q_OBJECT

private slots:
    void formatsTwentyFourHour()
    {
        QTemporaryDir dir;
        Backend backend(dir.filePath("s.ini"));
        backend.setTime(QDateTime(QDate(2026, 12, 1), QTime(15, 7, 9)));
        QCOMPARE(backend.hours(), QString("15"));
        QCOMPARE(backend.minutes(), QString("07"));
        QCOMPARE(backend.seconds(), QString("09"));
    }

    void formatsTwelveHour()
    {
        QTemporaryDir dir;
        Backend backend(dir.filePath("s.ini"));
        backend.toggleHourFormat();
        backend.setTime(QDateTime(QDate(2026, 12, 1), QTime(0, 5, 0)));
        QCOMPARE(backend.hours(), QString("12"));
        QCOMPARE(backend.period(), QString("AM"));
        backend.setTime(QDateTime(QDate(2026, 12, 1), QTime(15, 5, 0)));
        QCOMPARE(backend.hours(), QString("03"));
        QCOMPARE(backend.period(), QString("PM"));
    }

    void remembersPreferences()
    {
        QTemporaryDir dir;
        {
            Backend backend(dir.filePath("s.ini"));
            backend.toggleHourFormat();
            backend.toggleSeconds();
        }
        Backend again(dir.filePath("s.ini"));
        QVERIFY(!again.use24Hour());
        QVERIFY(!again.showSeconds());
    }

    void parsesWeather()
    {
        QTemporaryDir dir;
        Weather weather(dir.filePath("s.ini"), false);
        QVERIFY(!weather.available());
        QVERIFY(!weather.applyLocation({{"success", false}}));
        QVERIFY(weather.applyLocation({{"success", true}, {"city", "Cairo"}, {"latitude", 30.04}, {"longitude", 31.23}}));
        QVERIFY(!weather.applyWeather({{"current", QJsonObject{}}}));
        QVERIFY(weather.applyWeather({{"current", QJsonObject{{"temperature_2m", 18.6}}}}));
        QVERIFY(weather.available());
        QCOMPARE(weather.city(), QString("Cairo"));
        if (weather.fahrenheit())
            weather.toggleUnit();
        QCOMPARE(weather.temperature(), QString("19\u00B0C"));
        weather.toggleUnit();
        QCOMPARE(weather.temperature(), QString("65\u00B0F"));
    }

    void rememberstemperatureUnit()
    {
        QTemporaryDir dir;
        bool first;
        {
            Weather weather(dir.filePath("s.ini"), false);
            weather.toggleUnit();
            first = weather.fahrenheit();
        }
        Weather again(dir.filePath("s.ini"), false);
        QCOMPARE(again.fahrenheit(), first);
    }

    void parsesRichWeather()
    {
        QTemporaryDir dir;
        Weather weather(dir.filePath("s.ini"), false);
        if (weather.fahrenheit())
            weather.toggleUnit();
        const QJsonObject json = QJsonDocument::fromJson(R"({
            "utc_offset_seconds": 7200,
            "current": {"temperature_2m": 20.0, "apparent_temperature": 18.0, "weather_code": 61, "is_day": 0},
            "daily": {"temperature_2m_max": [23.4], "temperature_2m_min": [12.2],
                      "sunrise": ["2026-12-03T06:50"], "sunset": ["2026-12-03T16:55"]}
        })").object();
        QVERIFY(weather.applyWeather(json));
        QCOMPARE(weather.feelsLike(), QString("18\u00B0C"));
        QCOMPARE(weather.high(), QString("23\u00B0C"));
        QCOMPARE(weather.low(), QString("12\u00B0C"));
        QCOMPARE(weather.condition(), QString("Rain"));
        QVERIFY(weather.hasSun());
        QCOMPARE(weather.sunriseText(), QString("06:50"));
        QCOMPARE(weather.sunrise().toUTC().time(), QTime(4, 50));
        QCOMPARE(Weather::iconFor(0, false), QString::fromUtf8("🌙"));
    }

    void choosingACityOverridesIp()
    {
        QTemporaryDir dir;
        {
            Weather weather(dir.filePath("s.ini"), false);
            QVERIFY(!weather.applyGeocode({}));
            QCOMPARE(weather.note(), QString("City not found"));
            QVERIFY(weather.applyGeocode(QJsonDocument::fromJson(
                R"({"results":[{"name":"Tokyo","latitude":35.68,"longitude":139.69}]})").object()));
            QVERIFY(weather.manual());
            // A late IP answer must not replace the chosen city.
            QVERIFY(!weather.applyLocation({{"success", true}, {"city", "Cairo"}, {"latitude", 30.0}, {"longitude", 31.0}}));
            QCOMPARE(weather.city(), QString("Tokyo"));
        }
        Weather again(dir.filePath("s.ini"), false);
        QVERIFY(again.manual());
        QCOMPARE(again.city(), QString("Tokyo"));
    }

    void resolvesZones()
    {
        QCOMPARE(Zones::resolve("tokyo"), QString("Asia/Tokyo"));
        QCOMPARE(Zones::resolve("New York"), QString("America/New_York"));
        QCOMPARE(Zones::resolve("Europe/London"), QString("Europe/London"));
        QVERIFY(Zones::resolve("not-a-place").isEmpty());
    }

    void listsZones()
    {
        QTemporaryDir dir;
        {
            Zones zones(dir.filePath("s.ini"));
            QVERIFY(zones.add("Tokyo"));
            QVERIFY(!zones.add("Tokyo"));
            QVERIFY(!zones.add("nowhere at all"));
        }
        Zones zones(dir.filePath("s.ini"));
        QCOMPARE(zones.ids(), QStringList{"Asia/Tokyo"});
        const QDateTime now(QDate(2026, 12, 3), QTime(20, 0), QTimeZone::utc());
        const QVariantMap entry = zones.entries(now, true, zones.ids()).first().toMap();
        QCOMPARE(entry["time"].toString(), QString("05:00"));
        QCOMPARE(entry["delta"].toInt(), 1);
        QCOMPARE(entry["label"].toString(), QString("Tokyo"));
        zones.remove("Asia/Tokyo");
        QVERIFY(zones.ids().isEmpty());
    }

    void stopwatchAndCountdown()
    {
        QTemporaryDir dir;
        Timers timers(dir.filePath("s.ini"));
        qint64 clock = 1'000'000;
        QStringList sent;
        timers.setClock([&] { return clock; });
        timers.setNotifier([&](const QString &title, const QString &) { sent << title; });

        timers.startStopwatch();
        clock += 65'000;
        QCOMPARE(timers.display(), QString("01:05"));
        timers.toggle(); // pause
        clock += 30'000;
        QCOMPARE(timers.display(), QString("01:05"));
        timers.toggle();
        clock += 5'000;
        QCOMPARE(timers.display(), QString("01:10"));

        timers.startCountdown(2);
        clock += 60'000;
        QCOMPARE(timers.display(), QString("01:00"));
        QVERIFY(qAbs(timers.progress() - 0.5) < 0.01);
        timers.tick();
        QVERIFY(sent.isEmpty());
        clock += 60'000;
        timers.tick();
        QCOMPARE(sent, QStringList{"Timer finished"});
        QVERIFY(!timers.active());
    }

    void pomodoroCyclesThroughBreaks()
    {
        QTemporaryDir dir;
        Timers timers(dir.filePath("s.ini"));
        qint64 clock = 1'000'000;
        QStringList sent;
        timers.setClock([&] { return clock; });
        timers.setNotifier([&](const QString &title, const QString &) { sent << title; });

        timers.startPomodoro();
        QCOMPARE(timers.label(), QString("Focus"));
        QCOMPARE(timers.display(), QString("25:00"));
        clock += 25 * 60'000;
        timers.tick();
        QCOMPARE(timers.label(), QString("Break"));
        QCOMPARE(timers.display(), QString("05:00"));
        clock += 5 * 60'000;
        timers.tick();
        QCOMPARE(timers.label(), QString("Focus"));
        QCOMPARE(sent, (QStringList{"Focus session done", "Break over"}));
        for (int i = 0; i < 4; ++i) { // the 4th focus session earns the long break
            clock += 25 * 60'000;
            timers.tick();
            if (timers.label() == "Break" && timers.display() == "15:00")
                break;
            clock += 5 * 60'000;
            timers.tick();
        }
        QCOMPARE(timers.display(), QString("15:00"));
    }

    void alarmsFireOncePerDay()
    {
        QTemporaryDir dir;
        QStringList sent;
        {
            Timers timers(dir.filePath("s.ini"));
            QVERIFY(timers.addAlarm("7:30"));
            QVERIFY(!timers.addAlarm("7:30"));
            QVERIFY(!timers.addAlarm("25:00"));
            QCOMPARE(timers.alarms(), QStringList{"07:30"});
        }
        Timers timers(dir.filePath("s.ini"));
        QCOMPARE(timers.alarms(), QStringList{"07:30"});
        qint64 clock = QDateTime(QDate(2026, 12, 3), QTime(7, 29, 59)).toMSecsSinceEpoch();
        timers.setClock([&] { return clock; });
        timers.setNotifier([&](const QString &title, const QString &body) { sent << title + " " + body; });
        timers.tick();
        QVERIFY(sent.isEmpty());
        for (int i = 0; i < 5; ++i) {
            clock += 1000;
            timers.tick();
        }
        QCOMPARE(sent, QStringList{"Alarm 07:30"});
        clock += 24 * 3600 * 1000;
        timers.tick(); // next day, still 07:30:04
        QCOMPARE(sent.size(), 2);
    }

    void readsCalendarEvents()
    {
        const QByteArray ics =
            "BEGIN:VCALENDAR\r\n"
            "BEGIN:VEVENT\r\nSUMMARY:Dentist\r\nDTSTART:20261203T140000\r\nEND:VEVENT\r\n"
            "BEGIN:VEVENT\r\nSUMMARY:Stand\\, up\r\nDTSTART:20261201T090000\r\n"
            "RRULE:FREQ=WEEKLY;BYDAY=MO,TH\r\nEND:VEVENT\r\n"
            "BEGIN:VEVENT\r\nSUMMARY:Cancelled\r\nSTATUS:CANCELLED\r\nDTSTART:20261203T100000\r\nEND:VEVENT\r\n"
            "BEGIN:VEVENT\r\nSUMMARY:Holiday\r\nDTSTART;VALUE=DATE:20261203\r\nEND:VEVENT\r\n"
            "END:VCALENDAR\r\n";
        const QDateTime now(QDate(2026, 12, 3), QTime(8, 0));
        const auto events = Agenda::parse(ics, now, now.addSecs(36 * 3600));
        QStringList titles;
        for (const auto &e : events)
            titles << e.title;
        QVERIFY(!titles.contains("Cancelled"));
        QVERIFY(titles.contains("Dentist"));
        QVERIFY(titles.contains("Holiday"));
        QVERIFY(titles.contains("Stand, up")); // 3 Dec 2026 is a Thursday
        // The first timed event after 08:00 is the 09:00 stand-up.
        QVERIFY(Agenda::describe(events, now).endsWith("Stand, up"));
        QCOMPARE(Agenda::describe(events, QDateTime(QDate(2026, 12, 3), QTime(13, 0))).section("  ·  ", -1), QString("Dentist"));
        QCOMPARE(Agenda::describe(events, QDateTime(QDate(2026, 12, 3), QTime(13, 0))), QString("14:00  ·  Dentist"));
        QCOMPARE(Agenda::describe(events, QDateTime(QDate(2026, 12, 3), QTime(13, 0)), false), QString("2:00 PM  ·  Dentist"));
    }

    void dateExtras()
    {
        QTemporaryDir dir;
        Backend backend(dir.filePath("s.ini"));
        backend.setTime(QDateTime(QDate(2026, 12, 3), QTime(12, 0)));
        QVERIFY(backend.extraText().isEmpty());
        backend.cycleDateExtra();
        QCOMPARE(backend.extraText(), QString("Week 49 \u00B7 Day 337"));
        backend.cycleDateExtra();
        QVERIFY(backend.extraText().endsWith("1448"));
        QCOMPARE(backend.dateExtra(), 2);
        backend.cycleAppearance();
        QCOMPARE(backend.appearance(), 1);
    }

    void themeSwitchesToDark()
    {
        QTemporaryDir dir;
        Theme theme(dir.path());
        QCOMPARE(theme.ink(), QString("#111111"));
        theme.setDark(true);
        QCOMPARE(theme.ink(), QString("#F3EFE6"));
    }

    void themeFallsBack()
    {
        QTemporaryDir dir;
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#FFD60A"));
        QCOMPARE(theme.accentForeground(), QString("black"));
    }

    void themeReadsAccent()
    {
        QTemporaryDir dir;
        QDir(dir.path()).mkpath("theme");
        QFile colors(dir.path() + "/theme/colors.toml");
        QVERIFY(colors.open(QIODevice::WriteOnly));
        colors.write("accent = \"#112233\"\n");
        colors.close();

        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#112233"));
        QCOMPARE(theme.accentForeground(), QString("white"));
    }

    void themeFollowsHyprlandRounding()
    {
        QTemporaryDir dir;
        const QString response = dir.filePath("response.json"), command = dir.filePath("hyprctl");
        auto write = [](const QString &path, const QByteArray &data) {
            QFile file(path);
            return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
        };
        QVERIFY(write(command, "#!/bin/sh\ncat '" + response.toUtf8() + "'\n"));
        QVERIFY(QFile::setPermissions(command, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        QVERIFY(write(response, "{\"int\":0}"));

        Theme theme(dir.path(), nullptr, command);
        QCOMPARE(theme.radius(), 0);
        QVERIFY(write(response, "{\"int\":6}"));
        QTRY_COMPARE(theme.radius(), 6);
    }

    void translatorFallsBackToEnglish()
    {
        QTemporaryDir dir;
        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("en"));
        QVERIFY(translator.translate("Main", "Save").isNull());
    }

    void translatorFollowsTheLanguageFile()
    {
        QTemporaryDir dir;
        write(dir.path() + "/language", "pt-BR\n");
        write(dir.path() + "/pt.json", R"({"Save": "Guardar", "Open": "Abrir"})");
        write(dir.path() + "/pt-BR.json", R"({"Save": "Salvar"})");

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("pt-BR"));
        QCOMPARE(translator.translate("Main", "Save"), QString("Salvar"));
        QCOMPARE(translator.translate("Main", "Open"), QString("Abrir"));
        QVERIFY(translator.translate("Main", "Quit").isNull());
    }

    void translatorPicksPluralForms()
    {
        QTemporaryDir dir;
        write(dir.path() + "/language", "ru\n");
        write(dir.path() + "/en.json", R"({"%n clips": {"one": "%n clip", "other": "%n clips"}})");
        write(dir.path() + "/ru.json", R"({"%n clips": {"one": "%n клип", "few": "%n клипа", "many": "%n клипов", "other": "%n клипа"}})");

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 21), QString("%n клип"));
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 22), QString("%n клипа"));
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 25), QString("%n клипов"));
        QCOMPARE(Translator::pluralCategory("ar", 11), QString("many"));
        QCOMPARE(Translator::pluralCategory("ja", 1), QString("other"));
    }

private:
    static void write(const QString &path, const QByteArray &contents)
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(contents);
    }
};

QTEST_MAIN(ChronoTests)
#include "chrono_tests.moc"
