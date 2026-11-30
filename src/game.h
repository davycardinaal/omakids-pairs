#pragma once

#include <QAbstractListModel>
#include <QHash>
#include <QList>
#include <QRandomGenerator>
#include <QTimer>
#include <functional>

// The rules of Pairs and the computer opponent. The cards are the rows of
// this model, so the board redraws only the card that changed. Every flip goes
// through here: the view cannot turn over a third card, count a double click
// as a pair, or play during the computer's turn.
class Game : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int level READ level NOTIFY started)
    Q_PROPERTY(bool computersTurn READ computersTurn NOTIFY turnChanged)
    Q_PROPERTY(int childScore READ childScore NOTIFY scoreChanged)
    Q_PROPERTY(int computerScore READ computerScore NOTIFY scoreChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool over READ over NOTIFY overChanged)
    Q_PROPERTY(int target READ target NOTIFY targetChanged)
    Q_PROPERTY(int flipDuration READ flipDuration CONSTANT)

public:
    // Alone is a game without an opponent; the others set how well the
    // computer remembers.
    enum Level { Alone, Easy, Medium, Hard };
    enum Role { FaceRole = Qt::UserRole + 1, FaceUpRole, MatchedRole, ByComputerRole };

    explicit Game(quint32 seed, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int level() const { return m_level; }
    bool computersTurn() const { return m_computersTurn; }
    int childScore() const { return m_childScore; }
    int computerScore() const { return m_computerScore; }
    bool busy() const { return m_busy; }
    bool over() const { return m_over; }
    int target() const { return m_target; }
    int flipDuration() const { return FlipMs; }

    Q_INVOKABLE void start(int pairs, int level);
    // The child turns a card over; false when that is not allowed right now.
    Q_INVOKABLE bool flip(int index);

    // Scales every pause; the tests run at 0.
    void setTempo(double tempo) { m_tempo = tempo; }

    // The chance that the computer remembers a card it sees turned over.
    static double recall(int level);

    // The card the computer turns over next. It knows only `memory`, the
    // pictures of cards it saw and still remembers, so it never peeks at a
    // card it has not seen. `firstFace` is the picture of the card it already
    // turned this turn, or empty for its first card.
    static int pick(const QHash<int, QString> &memory, const QList<int> &faceDown, const QString &firstFace,
                    QRandomGenerator &random);

signals:
    void started();
    void turnChanged();
    void scoreChanged();
    void busyChanged();
    void overChanged();
    void targetChanged();

private:
    // Slow enough for a young child to follow what happens.
    static constexpr int FlipMs = 400, MatchMs = 700, MismatchMs = 1600, ThinkMs = 900, AimMs = 700,
                         LookMs = 900, EndMs = 900;

    struct Card {
        QString face;
        bool faceUp = false;
        bool matched = false;
        bool byComputer = false;
    };

    bool reveal(int index);
    void keepPair();
    void turnBack();
    void computerMove();
    void aim(int index, std::function<void()> then);
    void after(int ms, std::function<void()> next);
    void refreshBusy();
    void changed(int index);
    QList<int> faceDown() const;

    QRandomGenerator m_random;
    QList<Card> m_cards;
    QList<int> m_open;
    QHash<int, QString> m_memory;
    int m_level = Alone;
    bool m_computersTurn = false;
    int m_childScore = 0, m_computerScore = 0;
    bool m_busy = false, m_over = false;
    int m_target = -1;
    double m_tempo = 1;
    QTimer m_timer;
    std::function<void()> m_next;
};
