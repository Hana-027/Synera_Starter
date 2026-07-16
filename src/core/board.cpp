#include "core/board.h"
#include <algorithm>

Board::Board()
    : m_cells(ROWS * COLS, nullptr)
    , m_bench(BENCH, nullptr)
{}

// ── Board grid ────────────────────────────────────────────────────────────

bool Board::addUnit(Unit* unit, const QPoint& pos) {
    if (!unit) return false;
    if (!isValidPosition(pos)) return false;
    int idx = indexOf(pos);
    if (m_cells[idx]) return false; // occupied
    m_cells[idx]    = unit;
    m_boardPos[unit] = pos;
    unit->setPosition(pos);
    return true;
}

void Board::removeUnit(Unit* unit) {
    if (!unit || !m_boardPos.contains(unit)) return;
    QPoint pos = m_boardPos.value(unit);
    int idx = indexOf(pos);
    if (idx >= 0) m_cells[idx] = nullptr;
    m_boardPos.remove(unit);
}

Unit* Board::getUnitAt(const QPoint& pos) const {
    int idx = indexOf(pos);
    return (idx < 0) ? nullptr : m_cells[idx];
}

bool Board::hasUnitAt(const QPoint& pos) const {
    return getUnitAt(pos) != nullptr;
}

bool Board::isValidPosition(const QPoint& pos) const {
    return pos.x() >= 0 && pos.x() < COLS
        && pos.y() >= 0 && pos.y() < ROWS;
}

QPoint Board::positionOf(Unit* unit) const {
    return m_boardPos.value(unit, QPoint(-1,-1));
}

QVector<Unit*> Board::allBoardUnits() const {
    QVector<Unit*> result;
    for (Unit* u : m_cells)
        if (u) result.append(u);
    return result;
}

QVector<Unit*> Board::playerBoardUnits() const {
    QVector<Unit*> result;
    for (auto it = m_boardPos.constBegin(); it != m_boardPos.constEnd(); ++it) {
        Unit* unit = it.key();
        if (unit && unit->owner() == Owner::PlayerCtrl)
            result.append(unit);
    }
    return result;
}

QVector<Unit*> Board::enemyBoardUnits() const {
    QVector<Unit*> result;
    for (auto it = m_boardPos.constBegin(); it != m_boardPos.constEnd(); ++it) {
        Unit* unit = it.key();
        if (unit && unit->owner() == Owner::EnemyCtrl)
            result.append(unit);
    }
    return result;
}

int Board::playerBoardCount() const {
    return playerBoardUnits().size();
}

// ── Bench ─────────────────────────────────────────────────────────────────

bool Board::addToBench(Unit* unit, int slot) {
    if (!unit) return false;
    if (slot == -1) {
        for (int i = 0; i < BENCH; ++i)
            if (!m_bench[i]) { slot = i; break; }
    }
    if (slot < 0 || slot >= BENCH) return false;
    if (m_bench[slot]) return false;
    m_bench[slot]      = unit;
    m_benchSlot[unit]  = slot;
    return true;
}

void Board::removeFromBench(Unit* unit) {
    if (!unit || !m_benchSlot.contains(unit)) return;
    int slot = m_benchSlot.value(unit);
    if (slot >= 0 && slot < BENCH) m_bench[slot] = nullptr;
    m_benchSlot.remove(unit);
}

Unit* Board::getAtBench(int slot) const {
    if (slot < 0 || slot >= BENCH) return nullptr;
    return m_bench[slot];
}

bool Board::isBenchFull() const {
    for (Unit* u : m_bench)
        if (!u) return false;
    return true;
}

int Board::benchSlotOf(Unit* unit) const {
    return m_benchSlot.value(unit, -1);
}

QVector<Unit*> Board::allBenchUnits() const {
    QVector<Unit*> result;
    for (Unit* u : m_bench)
        if (u) result.append(u);
    return result;
}

// ── Combined ──────────────────────────────────────────────────────────────

bool Board::isOnBoard(Unit* unit) const { return m_boardPos.contains(unit); }
bool Board::isOnBench(Unit* unit) const { return m_benchSlot.contains(unit); }

void Board::clearBoard() {
    std::fill(m_cells.begin(), m_cells.end(), nullptr);
    m_boardPos.clear();
}

void Board::clearAll() {
    clearBoard();
    std::fill(m_bench.begin(), m_bench.end(), nullptr);
    m_benchSlot.clear();
}
