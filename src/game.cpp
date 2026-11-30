#include "game.h"

#include <algorithm>

// Animals a young child can name, drawn by the Noto Color Emoji font that
// Omarchy installs. Each game deals a random selection of them.
static const QStringList Faces = {
    "🐶", "🐱", "🐰", "🦊", "🐻", "🐼", "🐨", "🐯", "🦁", "🐮", "🐷", "🐸", "🐵", "🐔",
    "🐧", "🦉", "🐴", "🦄", "🐝", "🐞", "🐢", "🐙", "🦀", "🐠", "🐳", "🦋", "🐘", "🦒",
};

Game::Game(quint32 seed, QObject *parent) : QAbstractListModel(parent), m_random(seed) {
    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        // Taken out first, because the step usually schedules the next one.
        const auto next = std::move(m_next);
        m_next = nullptr;
        if (next)
            next();
    });
}

int Game::rowCount(const QModelIndex &parent) const {
    return parent.isValid() ? 0 : int(m_cards.size());
}

QVariant Game::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() >= m_cards.size())
        return {};
    const Card &card = m_cards[index.row()];
    switch (role) {
    case FaceRole: return card.face;
    case FaceUpRole: return card.faceUp;
    case MatchedRole: return card.matched;
    case ByComputerRole: return card.byComputer;
    }
    return {};
}

QHash<int, QByteArray> Game::roleNames() const {
    return {{FaceRole, "face"}, {FaceUpRole, "faceUp"}, {MatchedRole, "matched"}, {ByComputerRole, "byComputer"}};
}

double Game::recall(int level) {
    switch (level) {
    case Easy: return 0.2;
    case Medium: return 0.5;
    case Hard: return 0.95;
    }
    return 0;
}

void Game::start(int pairs, int level) {
    m_timer.stop();
    m_next = nullptr;

    QStringList faces = Faces;
    std::shuffle(faces.begin(), faces.end(), m_random);
    beginResetModel();
    m_cards.clear();
    for (int i = 0; i < qBound(1, pairs, int(faces.size())); ++i)
        m_cards << Card{faces[i]} << Card{faces[i]};
    std::shuffle(m_cards.begin(), m_cards.end(), m_random);
    endResetModel();

    m_level = qBound(int(Alone), level, int(Hard));
    m_open.clear();
    m_memory.clear();
    m_computersTurn = false;
    m_childScore = m_computerScore = 0;
    m_over = false;
    m_target = -1;
    emit started();
    emit turnChanged();
    emit scoreChanged();
    emit overChanged();
    emit targetChanged();
    refreshBusy();
}

bool Game::flip(int index) {
    return !m_computersTurn && reveal(index);
}

bool Game::reveal(int index) {
    if (m_over || m_open.size() == 2 || index < 0 || index >= m_cards.size() || m_cards[index].faceUp)
        return false;

    m_cards[index].faceUp = true;
    changed(index);
    // The computer sees every card that is turned over, the child's too, and
    // keeps it in mind as well as its level allows.
    if (m_level != Alone && m_random.bounded(1.0) < recall(m_level))
        m_memory.insert(index, m_cards[index].face);

    m_open << index;
    if (m_open.size() == 2) {
        refreshBusy();
        if (m_cards[m_open[0]].face == m_cards[m_open[1]].face)
            after(MatchMs, [this] { keepPair(); });
        else
            after(MismatchMs, [this] { turnBack(); });
    }
    return true;
}

void Game::keepPair() {
    for (const int index : std::as_const(m_open)) {
        m_cards[index].matched = true;
        m_cards[index].byComputer = m_computersTurn;
        m_memory.remove(index);
        changed(index);
    }
    ++(m_computersTurn ? m_computerScore : m_childScore);
    emit scoreChanged();
    m_open.clear();

    // A pair earns another turn, unless that was the last one.
    if (std::all_of(m_cards.cbegin(), m_cards.cend(), [](const Card &card) { return card.matched; })) {
        after(EndMs, [this] {
            m_over = true;
            m_target = -1;
            emit overChanged();
            emit targetChanged();
            refreshBusy();
        });
        return;
    }
    refreshBusy();
    if (m_computersTurn)
        after(ThinkMs, [this] { computerMove(); });
}

void Game::turnBack() {
    for (const int index : std::as_const(m_open)) {
        m_cards[index].faceUp = false;
        changed(index);
    }
    // Nothing can be turned until both cards have finished flipping back.
    after(FlipMs, [this] {
        m_open.clear();
        if (m_level != Alone) {
            m_computersTurn = !m_computersTurn;
            m_target = -1;
            emit turnChanged();
            emit targetChanged();
        }
        refreshBusy();
        if (m_computersTurn)
            after(ThinkMs, [this] { computerMove(); });
    });
}

void Game::computerMove() {
    const int first = pick(m_memory, faceDown(), {}, m_random);
    aim(first, [this, first] {
        reveal(first);
        after(LookMs, [this, first] {
            const int second = pick(m_memory, faceDown(), m_cards[first].face, m_random);
            aim(second, [this, second] { reveal(second); });
        });
    });
}

// Moves the computer's marker onto a card first, so a child sees which card it
// is about to turn.
void Game::aim(int index, std::function<void()> then) {
    // Scheduled before telling anyone, so a restart from a handler of the
    // signal also cancels this step.
    after(AimMs, std::move(then));
    m_target = index;
    emit targetChanged();
}

int Game::pick(const QHash<int, QString> &memory, const QList<int> &faceDown, const QString &firstFace,
               QRandomGenerator &random) {
    QList<int> unseen;
    QHash<QString, int> seen;
    for (const int index : faceDown) {
        const auto face = memory.constFind(index);
        if (face == memory.cend()) {
            unseen << index;
            continue;
        }
        // The partner of the card it just turned, or a pair it knows.
        if (!firstFace.isEmpty() && *face == firstFace)
            return index;
        if (firstFace.isEmpty() && seen.contains(*face))
            return seen.value(*face);
        seen.insert(*face, index);
    }
    // Otherwise a guess, at a card it does not remember when there is one.
    const QList<int> &from = unseen.isEmpty() ? faceDown : unseen;
    return from.isEmpty() ? -1 : from[random.bounded(int(from.size()))];
}

void Game::after(int ms, std::function<void()> next) {
    m_next = std::move(next);
    m_timer.start(int(ms * m_tempo));
}

void Game::refreshBusy() {
    const bool busy = m_over || m_computersTurn || m_open.size() == 2;
    if (busy != m_busy) {
        m_busy = busy;
        emit busyChanged();
    }
}

void Game::changed(int index) {
    emit dataChanged(this->index(index), this->index(index));
}

QList<int> Game::faceDown() const {
    QList<int> indexes;
    for (int i = 0; i < m_cards.size(); ++i)
        if (!m_cards[i].faceUp)
            indexes << i;
    return indexes;
}
