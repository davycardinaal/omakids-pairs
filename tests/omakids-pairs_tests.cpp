#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QTemporaryDir>
#include <QtTest>

#include "game.h"
#include "theme.h"
#include "translator.h"

class PairsTests : public QObject {
    Q_OBJECT

private slots:
    void dealsEachPictureTwiceFaceDown()
    {
        Game game(1);
        game.start(10, Game::Alone);
        QCOMPARE(game.rowCount(), 20);
        QHash<QString, int> count;
        for (int i = 0; i < game.rowCount(); ++i) {
            QVERIFY(!faceUp(game, i));
            ++count[face(game, i)];
        }
        QCOMPARE(count.size(), 10);
        for (const int n : std::as_const(count))
            QCOMPARE(n, 2);
    }

    void aPairScoresAndKeepsTheTurn()
    {
        Game game(2);
        game.setTempo(0);
        game.start(6, Game::Easy);
        const auto [a, b] = pair(game);
        QVERIFY(game.flip(a));
        QVERIFY(game.flip(b));
        QTRY_COMPARE(game.childScore(), 1);
        QVERIFY(matched(game, a) && matched(game, b));
        QVERIFY(faceUp(game, a) && faceUp(game, b));
        QVERIFY(!game.computersTurn());
        QVERIFY(!game.busy());
    }

    void aMismatchTurnsBackAndPassesTheTurn()
    {
        Game game(3);
        game.setTempo(0);
        game.start(6, Game::Medium);
        const auto [a, b] = mismatch(game);
        bool passed = false, turnedBack = false;
        connect(&game, &Game::turnChanged, &game, [&] {
            if (game.computersTurn() && !passed) {
                passed = true;
                turnedBack = !faceUp(game, a) && !faceUp(game, b);
            }
        });
        QVERIFY(game.flip(a));
        QVERIFY(game.flip(b));
        QTRY_VERIFY(passed);
        QVERIFY(turnedBack);
        QCOMPARE(game.childScore(), 0);
    }

    void aloneTheTurnStaysWithTheChild()
    {
        Game game(4);
        game.setTempo(0);
        game.start(6, Game::Alone);
        const auto [a, b] = mismatch(game);
        game.flip(a);
        game.flip(b);
        QTRY_VERIFY(!game.busy());
        QVERIFY(!faceUp(game, a) && !faceUp(game, b));
        QVERIFY(!game.computersTurn());
    }

    void blocksTheSameCardAndAThirdCard()
    {
        Game game(5);
        game.start(6, Game::Alone);
        const auto [a, b] = mismatch(game);
        QVERIFY(game.flip(a));
        QVERIFY(!game.flip(a));  // a double click is not a pair
        QVERIFY(game.flip(b));
        QVERIFY(game.busy());
        const int c = firstFaceDown(game);
        QVERIFY(!game.flip(c));
        QVERIFY(!faceUp(game, c));
    }

    // At the real pace: the cards are face down again, but still turning, so
    // the next flip has to wait for them.
    void blocksWhileCardsFlipBack()
    {
        Game game(6);
        game.start(6, Game::Alone);
        const auto [a, b] = mismatch(game);
        game.flip(a);
        game.flip(b);
        QTRY_VERIFY_WITH_TIMEOUT(!faceUp(game, a), 5000);
        QVERIFY(game.busy());
        QVERIFY(!game.flip(firstFaceDown(game)));
        QTRY_VERIFY_WITH_TIMEOUT(!game.busy(), 2000);
        QVERIFY(game.flip(firstFaceDown(game)));
    }

    void blocksTheChildDuringTheComputersTurn()
    {
        Game game(7);
        game.setTempo(0);
        game.start(6, Game::Hard);
        const auto [a, b] = mismatch(game);
        int tries = 0, flipped = 0;
        // Try a card at every step of the computer's turn.
        connect(&game, &Game::targetChanged, &game, [&] {
            if (!game.computersTurn())
                return;
            QVERIFY(game.busy());
            ++tries;
            flipped += game.flip(firstFaceDown(game));
        });
        game.flip(a);
        game.flip(b);
        QTRY_VERIFY(tries >= 2);
        QCOMPARE(flipped, 0);
    }

    void theComputerTakesAPairItRemembers()
    {
        QRandomGenerator random(8);
        const QHash<int, QString> memory{{2, "🐶"}, {5, "🐱"}, {7, "🐶"}};
        QCOMPARE(Game::pick(memory, {0, 1, 2, 3, 4, 5, 6, 7}, {}, random), 2);
        QCOMPARE(Game::pick(memory, {0, 1, 2, 3, 4, 5, 6, 7}, "🐶", random), 2);
        QCOMPARE(Game::pick(memory, {0, 1, 3, 4, 5, 6, 7}, "🐶", random), 7);
    }

    // Without a remembered match it guesses among the cards it has not seen,
    // and it is never told what an unseen card shows.
    void theComputerGuessesAtCardsItHasNotSeen()
    {
        QRandomGenerator random(9);
        const QHash<int, QString> memory{{0, "🐶"}, {1, "🐱"}};
        QSet<int> picks;
        for (int i = 0; i < 200; ++i) {
            picks << Game::pick(memory, {0, 1, 2, 3}, {}, random);
            picks << Game::pick(memory, {0, 1, 2, 3}, "🐸", random);
        }
        QCOMPARE(picks, (QSet<int>{2, 3}));
        QVERIFY(QList<int>({0, 1}).contains(Game::pick(memory, {0, 1}, "🐸", random)));  // only seen cards left
        QCOMPARE(Game::pick({}, {}, {}, random), -1);
    }

    void aHarderComputerRemembersMore()
    {
        QCOMPARE(Game::recall(Game::Alone), 0.0);
        QVERIFY(Game::recall(Game::Easy) <= 0.25);
        QVERIFY(Game::recall(Game::Easy) < Game::recall(Game::Medium));
        QVERIFY(Game::recall(Game::Medium) < Game::recall(Game::Hard));
        QVERIFY(Game::recall(Game::Hard) >= 0.9);
    }

    // A child who guesses wins far fewer pairs against the hard computer than
    // against the easy one, over many games.
    void theLevelDecidesHowWellTheComputerPlays()
    {
        int easy = 0, hard = 0;
        for (quint32 seed = 0; seed < 20; ++seed) {
            easy += playOut(seed, Game::Easy);
            hard += playOut(seed, Game::Hard);
        }
        QVERIFY2(hard > easy, qPrintable(QString("hard %1, easy %2").arg(hard).arg(easy)));
    }

    void restartingCancelsTheComputersTurn()
    {
        Game game(10);
        game.setTempo(0);
        game.start(6, Game::Hard);
        const auto [a, b] = mismatch(game);
        bool restarted = false;
        connect(&game, &Game::targetChanged, &game, [&] {
            if (game.computersTurn() && game.target() >= 0 && !restarted) {
                restarted = true;
                game.start(6, Game::Hard);
            }
        });
        game.flip(a);
        game.flip(b);
        QTRY_VERIFY(restarted);
        QTest::qWait(50);
        QVERIFY(!game.computersTurn());
        QVERIFY(!game.busy());
        for (int i = 0; i < game.rowCount(); ++i)
            QVERIFY(!faceUp(game, i));
    }

    void themeFallsBack()
    {
        QTemporaryDir dir;
        Theme theme(dir.path());
        QCOMPARE(theme.colors().value("accent").toString(), QString("#FFD60A"));
        QCOMPARE(theme.colors().value("mode").toString(), QString("dark"));
        QCOMPARE(theme.accentForeground(), QString("black"));
    }

    void themeReadsTheColors()
    {
        QTemporaryDir dir;
        QDir(dir.path()).mkpath("theme");
        write(dir.path() + "/theme/colors.toml",
              "mode = \"light\"\naccent = \"#112233\"\nbackground = \"#fafafa\"\ngreen = 'nope'\n");

        Theme theme(dir.path());
        QCOMPARE(theme.colors().value("accent").toString(), QString("#112233"));
        QCOMPARE(theme.colors().value("background").toString(), QString("#fafafa"));
        QCOMPARE(theme.colors().value("mode").toString(), QString("light"));
        QCOMPARE(theme.colors().value("green").toString(), QString("#7bd88f"));
        QCOMPARE(theme.accentForeground(), QString("white"));
    }

    void themeFollowsAThemeSwitch()
    {
        QTemporaryDir dir;
        QDir(dir.path()).mkpath("theme");
        write(dir.path() + "/theme/colors.toml", "accent = \"#112233\"\n");
        Theme theme(dir.path());
        QCOMPARE(theme.colors().value("accent").toString(), QString("#112233"));

        QFile::remove(dir.path() + "/theme/colors.toml");
        write(dir.path() + "/theme/colors.toml", "accent = \"#445566\"\n");
        QTRY_COMPARE(theme.colors().value("accent").toString(), QString("#445566"));
    }

    void translatorFallsBackToEnglish()
    {
        QTemporaryDir dir;
        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("en"));
        QVERIFY(translator.translate("Main", "Quit").isNull());
    }

    void translatorFollowsTheLanguageFile()
    {
        QTemporaryDir dir;
        write(dir.path() + "/language", "nl\n");
        write(dir.path() + "/nl.json", R"({"Quit": "Afsluiten"})");

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("nl"));
        QCOMPARE(translator.translate("Main", "Quit"), QString("Afsluiten"));
        QVERIFY(translator.translate("Main", "You won!").isNull());
    }

    void dutchCatalogIsValid()
    {
        QFile catalog(QFINDTESTDATA("../src/i18n/nl.json"));
        QVERIFY(catalog.open(QIODevice::ReadOnly));
        QJsonParseError error;
        const auto document = QJsonDocument::fromJson(catalog.readAll(), &error);
        QCOMPARE(error.error, QJsonParseError::NoError);
        QVERIFY(document.object().contains("You won!"));
    }

private:
    static QString face(const Game &game, int i) { return game.data(game.index(i), Game::FaceRole).toString(); }
    static bool faceUp(const Game &game, int i) { return game.data(game.index(i), Game::FaceUpRole).toBool(); }
    static bool matched(const Game &game, int i) { return game.data(game.index(i), Game::MatchedRole).toBool(); }

    static int firstFaceDown(const Game &game, int skip = -1)
    {
        for (int i = 0; i < game.rowCount(); ++i)
            if (i != skip && !faceUp(game, i))
                return i;
        return -1;
    }

    static std::pair<int, int> pair(const Game &game)
    {
        for (int i = 1; i < game.rowCount(); ++i)
            if (face(game, i) == face(game, 0))
                return {0, i};
        return {-1, -1};
    }

    static std::pair<int, int> mismatch(const Game &game)
    {
        for (int i = 1; i < game.rowCount(); ++i)
            if (face(game, i) != face(game, 0))
                return {0, i};
        return {-1, -1};
    }

    // Plays a 12-card game where the child always turns the first two face
    // down cards, and returns the computer's pairs.
    static int playOut(quint32 seed, int level)
    {
        Game game(seed);
        game.setTempo(0);
        game.start(6, level);
        QElapsedTimer clock;
        clock.start();
        while (!game.over() && clock.elapsed() < 5000) {
            if (!game.busy()) {
                const int a = firstFaceDown(game);
                game.flip(a);
                game.flip(firstFaceDown(game, a));
            }
            QTest::qWait(1);
        }
        if (!game.over() || game.childScore() + game.computerScore() != 6)
            qFatal("A game did not finish");
        return game.computerScore();
    }

    static void write(const QString &path, const QByteArray &contents)
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(contents);
    }
};

QTEST_MAIN(PairsTests)
#include "omakids-pairs_tests.moc"
