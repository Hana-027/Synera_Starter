#include "entity/unit.h"
#include "core/board.h"
#include "core/constants.h"
#include <QJsonArray>
#include <QSet>
#include <QHash>
#include <QStringList>
#include <QtMath>
#include <queue>
#include <climits>
#include <random>

namespace {

QVector<QPoint> hexNeighbors(const QPoint& p) {
    QVector<QPoint> result;
    result.reserve(6);

    const bool evenRow = (p.y() % 2 == 0);
    const QPoint offsets[6] = {
        QPoint(-1, 0),
        QPoint( 1, 0),
        evenRow ? QPoint( 0, -1) : QPoint(-1, -1),
        evenRow ? QPoint( 1, -1) : QPoint( 0, -1),
        evenRow ? QPoint( 0,  1) : QPoint(-1,  1),
        evenRow ? QPoint( 1,  1) : QPoint( 0,  1),
    };

    for (const QPoint& off : offsets) {
        QPoint nb = p + off;
        if (nb.x() < 0 || nb.x() >= BOARD_COLS) continue;
        if (nb.y() < 0 || nb.y() >= BOARD_ROWS) continue;
        result.append(nb);
    }
    return result;
}

int hexDistance(const QPoint& from, const QPoint& to) {
    if (from == to) return 0;
    if (from.x() < 0 || from.x() >= BOARD_COLS || from.y() < 0 || from.y() >= BOARD_ROWS) return INT_MAX;
    if (to.x() < 0 || to.x() >= BOARD_COLS || to.y() < 0 || to.y() >= BOARD_ROWS) return INT_MAX;

    const auto keyOf = [](const QPoint& p) { return p.y() * BOARD_COLS + p.x(); };
    QSet<int> seen;
    std::queue<QPair<QPoint, int>> q;
    seen.insert(keyOf(from));
    q.push(qMakePair(from, 0));

    while (!q.empty()) {
        const QPair<QPoint, int> cur = q.front();
        q.pop();
        for (const QPoint& nb : hexNeighbors(cur.first)) {
            if (seen.contains(keyOf(nb))) continue;
            if (nb == to) return cur.second + 1;
            seen.insert(keyOf(nb));
            q.push(qMakePair(nb, cur.second + 1));
        }
    }
    return INT_MAX;
}

float starSkillMult(int starLevel) {
    if (starLevel >= 3) return STAR3_SKILL_MULT;
    if (starLevel == 2) return STAR2_SKILL_MULT;
    return 1.0f;
}

VisualEffectType castEffectForType(const QString& typeName) {
    if (typeName == "Fighter") return VisualEffectType::CastWarrior;
    if (typeName == "Mage") return VisualEffectType::CastMage;
    if (typeName == "Archer") return VisualEffectType::CastRanger;
    if (typeName == "Knight") return VisualEffectType::CastKnight;
    if (typeName == "Priest") return VisualEffectType::CastHealer;
    if (typeName == "Assassin") return VisualEffectType::CastAssassin;
    return VisualEffectType::CastMage;
}

} // namespace

static std::mt19937& unitRng() {
    static std::mt19937 r(std::random_device{}());
    return r;
}

static QString campTypeName(Camp c) {
    switch (c) {
    case Camp::Empire: return "Empire";
    case Camp::Arcane: return "Arcane";
    case Camp::Wild:   return "Wild";
    case Camp::Holy:   return "Holy";
    case Camp::Shadow: return "Shadow";
    }
    return "Empire";
}

int Unit::s_nextId = 1;

Unit::Unit(const QString& typeName, const QString& displayName,
           int hp, int atk, int range, int maxMana, int attackCd)
    : m_id(s_nextId++)
    , m_typeName(typeName)
    , m_displayName(displayName)
    , m_baseHp(hp), m_baseAtk(atk), m_baseRange(range)
    , m_baseMaxMana(maxMana), m_baseAttackCd(attackCd)
    , m_maxHp(hp), m_hp(hp)
    , m_atk(atk)
    , m_range(range)
    , m_maxMana(maxMana), m_mana(0)
    , m_attackCd(attackCd)
{}

void Unit::setStarLevel(int s) {
    m_starLevel = qBound(1, s, MAX_STAR);
    recalcStats();
}

QString Unit::campName() const {
    switch (m_camp) {
    case Camp::Empire: return QString::fromUtf8("王国");
    case Camp::Arcane: return QString::fromUtf8("奥术");
    case Camp::Wild:   return QString::fromUtf8("自然");
    case Camp::Holy:   return QString::fromUtf8("圣光");
    case Camp::Shadow: return QString::fromUtf8("暗影");
    }
    return QString::fromUtf8("王国");
}

QString Unit::buffSummary() const {
    QStringList parts;
    if (m_shieldHp > 0)
        parts << QString::fromUtf8("护盾%1").arg(m_shieldHp);
    if (m_stunTimer > 0)
        parts << QString::fromUtf8("眩晕");
    if (m_regenAmount > 0)
        parts << QString::fromUtf8("回血");
    if (m_doubleAttackChance > 0.f)
        parts << QString::fromUtf8("连击%1%").arg(static_cast<int>(m_doubleAttackChance * 100));
    if (m_critChance > 0.f)
        parts << QString::fromUtf8("暴击%1%").arg(static_cast<int>(m_critChance * 100));
    if (m_lifestealRatio > 0.f)
        parts << QString::fromUtf8("吸血%1%").arg(static_cast<int>(m_lifestealRatio * 100));
    if (m_skillDmgMult > 1.01f)
        parts << QString::fromUtf8("技能×%1").arg(m_skillDmgMult, 0, 'f', 1);
    return parts.isEmpty() ? QString::fromUtf8("无") : parts.join(QString::fromUtf8("、"));
}

void Unit::pushVisualEffect(VisualEffectType type, const Unit* target) {
    if (!target) return;
    m_visualEffects.append({type, m_id, target->id()});
}

QVector<VisualEffectEvent> Unit::takeVisualEffects() {
    QVector<VisualEffectEvent> out = m_visualEffects;
    m_visualEffects.clear();
    return out;
}

void Unit::setSkillDmgMult(float f) {
    m_skillDmgMult = starSkillMult(m_starLevel) * f;
}

void Unit::recalcStats() {
    float hpMult = 1.0f;
    float atkMult = 1.0f;
    float manaMult = 1.0f;
    float cdMult = 1.0f;
    if (m_starLevel >= 3) {
        hpMult = STAR3_HP_MULT;
        atkMult = STAR3_ATK_MULT;
        manaMult = STAR3_MANA_MULT;
        cdMult = STAR3_ATTACK_CD_MULT;
    } else if (m_starLevel == 2) {
        hpMult = STAR2_HP_MULT;
        atkMult = STAR2_ATK_MULT;
        manaMult = STAR2_MANA_MULT;
        cdMult = STAR2_ATTACK_CD_MULT;
    }
    m_maxHp    = static_cast<int>(m_baseHp    * hpMult);
    m_atk      = static_cast<int>(m_baseAtk   * atkMult);
    m_range    = m_baseRange;
    m_maxMana  = static_cast<int>(m_baseMaxMana * manaMult);
    m_attackCd = static_cast<int>(m_baseAttackCd * cdMult);
    m_lifestealRatio = 0.f;

    for (int i = 0; i < equipSlots(); ++i) {
        if (!m_equip[i].isValid()) continue;
        m_maxHp    += m_equip[i].hpBonus();
        m_atk      += m_equip[i].atkBonus();
        m_maxMana  -= m_equip[i].maxManaReduction();
        m_attackCd  = static_cast<int>(m_attackCd * m_equip[i].attackCdMult());
        if (m_equip[i].hasLifesteal()) m_lifestealRatio = 0.20f;
    }
    if (m_maxMana < 20)  m_maxMana  = 20;
    if (m_maxHp   < 1)   m_maxHp    = 1;
    if (m_attackCd < 10) m_attackCd = 10;
    if (m_hp > m_maxHp)  m_hp       = m_maxHp;
}

void Unit::resetForCombat() {
    recalcStats();
    m_hp           = m_maxHp;
    m_mana         = 0;
    m_state        = UnitState::Idle;
    m_target       = nullptr;
    m_path.clear();
    m_attackTimer  = 0;
    m_moveTimer    = 0;
    m_stunTimer    = 0;
    m_shieldHp     = 0;
    m_doubleAttackChance = 0.f;
    m_critChance   = 0.f;
    m_regenTimer   = 0;
    m_regenAmount  = 0;
    m_skillDmgMult = starSkillMult(m_starLevel);
    m_visualEffects.clear();
    // lifesteal re-applied by recalcStats above
}

bool Unit::canEquip() const {
    for (int i = 0; i < equipSlots(); ++i)
        if (!m_equip[i].isValid()) return true;
    return false;
}

bool Unit::applyEquip(const Equipment& e) {
    for (int i = 0; i < equipSlots(); ++i) {
        if (!m_equip[i].isValid()) {
            m_equip[i] = e;
            recalcStats();
            trySynthesize();
            return true;
        }
    }
    return false;
}

void Unit::removeEquip(int slot) {
    if (slot < 0 || slot >= 2) return;
    m_equip[slot] = Equipment{};
    recalcStats();
}

void Unit::trySynthesize() {
    if (equipSlots() < 2) return;
    if (!m_equip[0].isValid() || !m_equip[1].isValid()) return;
    EquipType result;
    if (Equipment::canSynthesize(m_equip[0].type, m_equip[1].type, result)) {
        m_equip[0] = Equipment{result};
        m_equip[1] = Equipment{};
        recalcStats();
    }
}

void Unit::takeDamage(int dmg) {
    if (m_state == UnitState::Dead) return;
    if (m_shieldHp > 0) {
        int absorbed = qMin(dmg, m_shieldHp);
        m_shieldHp  -= absorbed;
        dmg         -= absorbed;
    }
    m_hp -= dmg;
    if (m_hp <= 0) { m_hp = 0; m_state = UnitState::Dead; }
}

void Unit::heal(int amount) {
    if (m_state == UnitState::Dead) return;
    m_hp = qMin(m_hp + amount, m_maxHp);
}

void Unit::gainMana(int amount) {
    m_mana = qMin(m_mana + amount, m_maxMana);
}

void Unit::applyFlatHpBonus(int bonus) {
    if (bonus <= 0 || m_state == UnitState::Dead) return;
    m_maxHp += bonus;
    m_hp    += bonus;
}

// ── Combat update ──────────────────────────────────────────────────────────

void Unit::updateCombat(QVector<Unit*>& all, Board& board) {
    if (m_state == UnitState::Dead) return;

    if (m_stunTimer > 0) { --m_stunTimer; return; }

    if (m_regenAmount > 0) {
        ++m_regenTimer;
        if (m_regenTimer >= FPS * 3) { heal(m_regenAmount); m_regenTimer = 0; }
    }

    if (m_target && (!m_target->isAlive()))
        m_target = nullptr;

    if (!m_target)
        m_target = findTarget(all);

    if (!m_target) { m_state = UnitState::Idle; return; }

    if (m_mana >= m_maxMana) {
        m_state = UnitState::Casting;
        pushVisualEffect(castEffectForType(m_typeName), this);
        castSkill(all, board);
        m_mana  = 0;
        m_state = UnitState::Idle;
        return;
    }

    if (inAttackRange(m_target)) {
        m_state = UnitState::Attacking;
        if (m_attackTimer > 0) {
            --m_attackTimer;
        } else {
            doAttack(m_target);
            m_attackTimer = m_attackCd;
            std::uniform_real_distribution<float> d(0.0f, 1.0f);
            if (m_doubleAttackChance > 0.f && d(unitRng()) < m_doubleAttackChance) {
                if (m_target && m_target->isAlive()) doAttack(m_target);
            }
        }
    } else {
        m_state = UnitState::Moving;
        if (m_moveTimer > 0) { --m_moveTimer; }
        else { stepMove(board, all); m_moveTimer = DEF_MOVE_CD; }
    }
}

Unit* Unit::findTarget(const QVector<Unit*>& all) const {
    Unit* best = nullptr;
    int bestDist = INT_MAX;
    int bestHp = INT_MAX;
    QPoint bestPos(INT_MAX, INT_MAX);

    for (Unit* u : all) {
        if (!u || !u->isAlive()) continue;
        if (u->owner() == m_owner) continue;

        const int d = hexDistance(m_pos, u->m_pos);
        const QPoint pos = u->m_pos;

        bool better = false;
        if (d < bestDist) {
            better = true;
        } else if (d == bestDist) {
            if (u->m_hp < bestHp) better = true;
            else if (u->m_hp == bestHp) {
                if (pos.x() < bestPos.x()) better = true;
                else if (pos.x() == bestPos.x() && pos.y() < bestPos.y()) better = true;
            }
        }

        if (better) {
            best = u;
            bestDist = d;
            bestHp = u->m_hp;
            bestPos = pos;
        }
    }
    return best;
}

bool Unit::inAttackRange(const Unit* t) const {
    if (!t) return false;
    return hexDistance(m_pos, t->m_pos) <= m_range;
}

void Unit::doAttack(Unit* t) {
    if (!t || !t->isAlive()) return;
    if (m_range > 1) {
        if (m_typeName == "Archer") pushVisualEffect(VisualEffectType::Arrow, t);
        else if (m_typeName == "Mage") pushVisualEffect(VisualEffectType::Frost, t);
        else if (m_typeName == "Priest") pushVisualEffect(VisualEffectType::Holy, t);
    }
    int dmg = m_atk;
    std::uniform_real_distribution<float> d(0.0f, 1.0f);
    if (m_critChance > 0.f && d(unitRng()) < m_critChance)
        dmg *= 2;
    t->takeDamage(dmg);
    if (m_lifestealRatio > 0.f)
        heal(static_cast<int>(dmg * m_lifestealRatio));
    const int manaGain = (m_starLevel >= 3) ? STAR3_MANA_PER_ATTACK
                       : (m_starLevel == 2) ? STAR2_MANA_PER_ATTACK
                       : MANA_PER_ATTACK;
    gainMana(manaGain);
}

// Hex-grid BFS
QVector<QPoint> Unit::bfsPath(QPoint from, QPoint goal,
                               const Board& board,
                               const QVector<Unit*>& all) const {
    Q_UNUSED(board);
    const auto keyOf = [](const QPoint& p) { return p.y() * BOARD_COLS + p.x(); };
    QSet<int> blocked;
    for (const Unit* u : all) {
        if (!u || u == this || u == m_target) continue;
        if (u->m_pos.x() < 0 || u->m_pos.y() < 0) continue;
        blocked.insert(keyOf(u->m_pos));
    }

    QHash<int, QPoint> came;
    std::queue<QPoint> q;
    const QPoint sentinel(-999, -999);
    came[keyOf(from)] = sentinel;
    q.push(from);

    while (!q.empty()) {
        QPoint cur = q.front(); q.pop();
        if (cur == goal) break;
        for (const QPoint& nb : hexNeighbors(cur)) {
            const int nbKey = keyOf(nb);
            if (came.contains(nbKey)) continue;
            if (blocked.contains(nbKey) && nb != goal) continue;
            came[nbKey] = cur;
            q.push(nb);
        }
    }

    if (!came.contains(keyOf(goal))) return {};

    QVector<QPoint> path;
    QPoint cur = goal;
    while (cur != sentinel) { path.prepend(cur); cur = came[keyOf(cur)]; }
    if (!path.isEmpty() && path.first() == from)
        path.removeFirst();
    return path;
}

void Unit::stepMove(Board& board, const QVector<Unit*>& all) {
    if (!m_target) return;
    if (inAttackRange(m_target)) return;

    QPoint targetPos = m_target->m_pos;
    QPoint bestGoal(-1,-1);
    int bestDist = INT_MAX;

    for (const QPoint& nb : hexNeighbors(targetPos)) {
        bool occ = false;
        for (const Unit* u : all) {
            if (!u || u == this) continue;
            if (u->m_pos == nb) { occ = true; break; }
        }
        if (occ && nb != m_pos) continue;
        const int dist = hexDistance(m_pos, nb);
        if (dist < bestDist) { bestDist = dist; bestGoal = nb; }
    }

    if (bestGoal == QPoint(-1,-1) || bestGoal == m_pos) return;

    if (m_path.isEmpty())
        m_path = bfsPath(m_pos, bestGoal, board, all);

    if (m_path.isEmpty()) return;

    QPoint next = m_path.first();
    for (const Unit* u : all) {
        if (!u || u == this) continue;
        if (u->m_pos == next) { m_path.clear(); return; }
    }

    board.removeUnit(this);
    if (!board.addUnit(this, next)) {
        board.addUnit(this, m_pos);
        m_path.clear();
        return;
    }
    m_path.removeFirst();
}

// ── Serialization ─────────────────────────────────────────────────────────

static QString equipTypeName(EquipType t) {
    switch (t) {
    case EquipType::IronSword:    return "IronSword";
    case EquipType::ChainMail:    return "ChainMail";
    case EquipType::SpeedGloves:  return "SpeedGloves";
    case EquipType::BlueCrystal:  return "BlueCrystal";
    case EquipType::SoulArmor:    return "SoulArmor";
    case EquipType::BloodBlade:   return "BloodBlade";
    case EquipType::FrostCrystal: return "FrostCrystal";
    default:                      return "None";
    }
}

QJsonObject Unit::toJson() const {
    QJsonObject obj;
    obj["type"]   = m_typeName;
    obj["camp"]   = campTypeName(m_camp);
    obj["star"]   = m_starLevel;
    obj["owner"]  = (m_owner == Owner::PlayerCtrl) ? "Player" : "Enemy";
    obj["posX"]   = m_pos.x();
    obj["posY"]   = m_pos.y();
    obj["hp"]     = m_hp;
    obj["mana"]   = m_mana;
    obj["state"]  = static_cast<int>(m_state);
    obj["equip0"] = equipTypeName(m_equip[0].type);
    obj["equip1"] = equipTypeName(m_equip[1].type);
    return obj;
}
