// pairs-game — the Pairs card game for children, in the Omarchy theme.

#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QRandomGenerator>
#include <QUrl>

#include "game.h"
#include "theme.h"
#include "translator.h"

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    app.setApplicationName("pairs-game");
    app.setApplicationVersion("1.0.0");

    // Matches the window to pairs-game.desktop, so the compositor (Wayland
    // app_id) and the launcher pick up the installed icon.
    app.setDesktopFileName("pairs-game");
    app.setWindowIcon(QIcon::fromTheme("pairs-game"));

    QQuickStyle::setStyle("Material");

    // Installed before anything is translated, and every qsTr() binding is
    // re-evaluated when the Omarchy language changes.
    Translator translator;
    app.installTranslator(&translator);

    Theme theme;
    // PAIRS_GAME_SEED deals the same cards every run, for scripted checks.
    Game game(qEnvironmentVariableIsSet("PAIRS_GAME_SEED") ? quint32(qEnvironmentVariableIntValue("PAIRS_GAME_SEED"))
                                                               : QRandomGenerator::global()->generate());

    QQmlApplicationEngine engine;
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    engine.rootContext()->setContextProperty("theme", &theme);
    engine.rootContext()->setContextProperty("game", &game);
    engine.load(QUrl("qrc:/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;

    return app.exec();
}
