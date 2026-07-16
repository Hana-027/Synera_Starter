#include "core/combat.h"
#include "core/constants.h"
#include "entity/unitfactory.h"
#include "entity/fighter.h"
#include "entity/mage.h"
#include "entity/archer.h"
#include "entity/knight.h"
#include "entity/priest.h"
#include "entity/assassin.h"
#include <random>
#include <algorithm>

static std::mt19937& rng() {
    static std::mt19937 r(std::random_device{}());
    return r;
}

Combat::Combat(QObject* parent) : QObject(parent) {}

Combat::~Combat() {
    m_allUnits.clear();
    m_playerStartPositions.clear();
    qDeleteAll(m_enemyOwned);
    m_enemyOwned.clear();
}

void Combat::reset() {
    m_allUnits.clear();
    qDeleteAll(m_enemyOwned);
    m_enemyOwned.clear();
    m_playerStartPositions.clear();
    m_running = false;
    m_frameCount = 0;
}

void Combat::restore(const QVector<Unit*>& playerUnits, const QVector<Unit*>& enemyUnits, bool running) {
    m_allUnits.clear();
    m_enemyOwned.clear();
    m_playerStartPositions.clear();

    for (Unit* u : playerUnits) {
        if (!u) continue;
        m_playerStartPositions.append(qMakePair(u, u->position()));
        m_allUnits.append(u);
    }

    for (Unit* u : enemyUnits) {
        if (!u) continue;
        u->setOwner(Owner::EnemyCtrl);
        m_allUnits.append(u);
        m_enemyOwned.append(u);
    }

    m_running = running && !m_allUnits.isEmpty() && !m_enemyOwned.isEmpty();
    m_frameCount = 0;
}

void Combat::prepare(Board& board, int roundNumber) {
    m_allUnits.clear();
    m_playerStartPositions.clear();
    // Clean up previous enemy units
    qDeleteAll(m_enemyOwned);
    m_enemyOwned.clear();
    m_running    = true;
    m_frameCount = 0;

    // Collect player board units and reset them for combat
    QVector<Unit*> playerUnits = board.playerBoardUnits();
    for (Unit* u : playerUnits) {
        m_playerStartPositions.append(qMakePair(u, board.positionOf(u)));
        u->resetForCombat();
        m_allUnits.append(u);
    }

    // Apply synergy buffs
    Synergy::applyBuffs(m_allUnits);

    // Spawn enemies
    spawnEnemies(board, roundNumber);
}

void Combat::preparePvP(Board& board, const QVector<Unit*>& remoteUnits) {
    m_allUnits.clear();
    m_playerStartPositions.clear();
    qDeleteAll(m_enemyOwned);
    m_enemyOwned.clear();
    m_running = true;
    m_frameCount = 0;

    QVector<Unit*> playerUnits = board.playerBoardUnits();
    for (Unit* u : playerUnits) {
        if (!u) continue;
        m_playerStartPositions.append(qMakePair(u, board.positionOf(u)));
        u->resetForCombat();
        m_allUnits.append(u);
    }

    for (Unit* enemy : remoteUnits) {
        if (!enemy) continue;
        enemy->setOwner(Owner::EnemyCtrl);
        enemy->resetForCombat();
        QPoint pos = enemy->position();
        if (pos.x() < 0 || pos.x() >= BOARD_COLS || pos.y() < 0 || pos.y() >= PLAYER_ROW) {
            pos = QPoint(qBound(0, pos.x(), BOARD_COLS - 1), qBound(0, pos.y(), PLAYER_ROW - 1));
            enemy->setPos(pos);
        }
        if (!board.addUnit(enemy, pos)) {
            bool placed = false;
            for (int row = 0; row < PLAYER_ROW && !placed; ++row) {
                for (int col = 0; col < BOARD_COLS && !placed; ++col) {
                    QPoint fallback(col, row);
                    if (!board.hasUnitAt(fallback) && board.addUnit(enemy, fallback)) {
                        placed = true;
                    }
                }
            }
            if (!placed) {
                delete enemy;
                continue;
            }
        }
        m_allUnits.append(enemy);
        m_enemyOwned.append(enemy);
    }

    Synergy::applyBuffs(m_allUnits);
    if (playerUnits.isEmpty() || m_enemyOwned.isEmpty())
        m_running = false;
}

// Enemy roster by round
static const char* kRosters[][6] = {
    // Round 1
    {"Fighter", "Archer", nullptr, nullptr, nullptr, nullptr},
    // Round 2
    {"Fighter", "Fighter", "Archer", "Knight", nullptr, nullptr},
    // Round 3
    {"Fighter", "Fighter", "Archer", "Archer", "Knight", "Mage"},
    // Round 4+  (scaled dynamically)
    {"Fighter", "Mage", "Archer", "Knight", "Priest", "Assassin"},
};

void Combat::spawnEnemies(Board& board, int roundNumber) {
    int rosterIdx = qMin(roundNumber - 1, 3);
    const char** roster = kRosters[rosterIdx];

    // Count enemies for this round
    QVector<QString> types;
    for (int i = 0; i < 6 && roster[i]; ++i)
        types.append(roster[i]);

    // For rounds > 4, add more enemies
    if (roundNumber > 4) {
        int extras = (roundNumber - 4);
        QStringList all = UnitFactory::allTypes();
        std::uniform_int_distribution<int> d(0, static_cast<int>(all.size()-1));
        for (int i = 0; i < extras && types.size() < 8; ++i)
            types.append(all[d(rng())]);
    }

    // Place on enemy half, spread across rows 0-3
    QVector<QPoint> enemyPositions;
    for (int row = 0; row < PLAYER_ROW; ++row)
        for (int col = 0; col < BOARD_COLS; ++col)
            enemyPositions.append(QPoint(col, row));
    std::shuffle(enemyPositions.begin(), enemyPositions.end(), rng());

    int placed = 0;
    for (int i = 0; i < types.size() && placed < static_cast<int>(enemyPositions.size()); ++i) {
        Unit* enemy = makeEnemy(types[i], roundNumber);
        if (!enemy) continue;
        QPoint pos = enemyPositions[placed++];
        enemy->setOwner(Owner::EnemyCtrl);
        board.addUnit(enemy, pos);
        m_allUnits.append(enemy);
        m_enemyOwned.append(enemy);
    }
}

Unit* Combat::makeEnemy(const QString& type, int round) {
    Unit* u = UnitFactory::create(type);
    if (!u) return nullptr;

    // Scale stats every 3 rounds by 20%
    int scaleTiers = (round - 1) / 3;
    float scaleMult = 1.0f;
    for (int i = 0; i < scaleTiers; ++i) scaleMult *= 1.20f;

    // Apply scaling via star level for simplicity (>= tier 2 -> 2-star)
    if (scaleMult >= STAR2_MULT) u->setStarLevel(2);

    u->resetForCombat();

    // Manual HP/ATK scaling for non-star tiers
    if (scaleMult > 1.0f && scaleMult < STAR2_MULT) {
        u->setHp(static_cast<int>(u->maxHp() * scaleMult));
    }

    return u;
}

CombatResult Combat::tick(Board& board) {
    if (!m_running) return CombatResult::Ongoing;
    ++m_frameCount;

    for (Unit* u : m_allUnits) {
        if (u && u->isAlive())
            u->updateCombat(m_allUnits, board);
    }

    // Check win/loss
    bool anyPlayerAlive = false, anyEnemyAlive = false;
    for (Unit* u : m_allUnits) {
        if (!u || !u->isAlive()) continue;
        if (u->owner() == Owner::PlayerCtrl) anyPlayerAlive = true;
        else                                  anyEnemyAlive  = true;
    }

    if (!anyEnemyAlive) { m_running = false; return CombatResult::PlayerWon; }
    if (!anyPlayerAlive){ m_running = false; return CombatResult::PlayerLost; }
    return CombatResult::Ongoing;
}

void Combat::cleanup(Board& board) {
    for (Unit* enemy : m_enemyOwned) {
        if (enemy) board.removeUnit(enemy);
    }
    qDeleteAll(m_enemyOwned);
    m_enemyOwned.clear();

    for (const auto& entry : m_playerStartPositions) {
        Unit* unit = entry.first;
        if (unit)
            board.removeUnit(unit);
    }
    for (const auto& entry : m_playerStartPositions) {
        Unit* unit = entry.first;
        if (!unit) continue;
        unit->setPos(entry.second);
        board.addUnit(unit, entry.second);
    }
    m_playerStartPositions.clear();
    m_allUnits.clear();
    m_running = false;
}
