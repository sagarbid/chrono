// chrono — an elegant animated clock.

#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QUrl>

#include "backend.h"
#include "theme.h"
#include "translator.h"
#include "agenda.h"
#include "timers.h"
#include "weather.h"
#include "zones.h"

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    app.setApplicationName("chrono");
    app.setApplicationVersion("0.2.0");

    // Matches the window to chrono.desktop, so the compositor (Wayland app_id)
    // and the launcher pick up the installed icon.
    app.setDesktopFileName("chrono");
    app.setWindowIcon(QIcon::fromTheme("chrono"));

    QQuickStyle::setStyle("Material");

    Translator translator;
    app.installTranslator(&translator);

    Theme theme;
    Backend backend;
    // `chrono --screensaver` is meant for an idle daemon: full screen, dimmed,
    // and it quits on the first touch of the keyboard or mouse.
    backend.setScreensaver(app.arguments().contains("--screensaver"));
    Weather weather;
    Zones zones;
    Timers timers;
    Agenda agenda;
    QObject::connect(&backend, &Backend::timeChanged, &timers, &Timers::tick);
    agenda.setUse24Hour(backend.use24Hour());
    QObject::connect(&backend, &Backend::settingsChanged, &agenda, [&] { agenda.setUse24Hour(backend.use24Hour()); });
    QObject::connect(&backend, &Backend::timeChanged, &agenda, [&] { agenda.tick(backend.now()); });

    QQmlApplicationEngine engine;
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    engine.rootContext()->setContextProperty("translator", &translator);
    engine.rootContext()->setContextProperty("theme", &theme);
    engine.rootContext()->setContextProperty("backend", &backend);
    engine.rootContext()->setContextProperty("weather", &weather);
    engine.rootContext()->setContextProperty("zones", &zones);
    engine.rootContext()->setContextProperty("timers", &timers);
    engine.rootContext()->setContextProperty("agenda", &agenda);
    engine.load(QUrl("qrc:/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;

    return app.exec();
}
