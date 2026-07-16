#include "core/shop.h"
#include "entity/unitfactory.h"
#include <random>
#include <algorithm>
#include <QtGlobal>
#include <QDateTime>
#include <QStringList>
#include <chrono>
#include <cstdint>

static std::mt19937& rng() {
    static std::mt19937 r([]{
        std::random_device rd;
        const auto now = static_cast<unsigned int>(
            std::chrono::high_resolution_clock::now().time_since_epoch().count());
        const auto addr = static_cast<unsigned int>(
            reinterpret_cast<std::uintptr_t>(&rd));
        std::seed_seq seed{
            rd(), rd(), rd(), rd(),
            now,
            addr,
            static_cast<unsigned int>(QDateTime::currentMSecsSinceEpoch())
        };
        return std::mt19937(seed);
    }());
    return r;
}

Shop::Shop(QObject* parent) : QObject(parent) {
    m_slots.resize(SHOP_SLOTS, nullptr);
    populateShop();
}

void Shop::resetEconomy() {
    for (Unit* u : m_slots) delete u;
    m_slots.fill(nullptr, SHOP_SLOTS);
    m_equipPool.clear();
    m_gold       = INIT_GOLD;
    m_hp         = INIT_HP;
    m_popCap     = INIT_POP_CAP;
    m_round      = 1;
    m_winStreak  = 0;
    m_lossStreak = 0;
    populateShop();
    emit goldChanged(m_gold);
    emit hpChanged(m_hp);
    emit popCapChanged(m_popCap);
    emit roundChanged(m_round);
    emit shopRefreshed();
    emit equipPoolChanged();
}

Shop::~Shop() {
    for (Unit* u : m_slots) delete u;
    m_slots.clear();
}

bool Shop::spendGold(int g) {
    if (m_gold < g) return false;
    m_gold -= g;
    emit goldChanged(m_gold);
    return true;
}

Unit* Shop::slotUnit(int i) const {
    if (i < 0 || i >= m_slots.size()) return nullptr;
    return m_slots[i];
}

bool Shop::refreshShop() {
    if (!spendGold(REFRESH_COST)) return false;
    forceRefresh();
    return true;
}

void Shop::forceRefresh() {
    for (Unit* u : m_slots) delete u;
    populateShop();
    emit shopRefreshed();
}

Unit* Shop::buySlot(int i) {
    if (i < 0 || i >= m_slots.size()) return nullptr;
    if (!m_slots[i]) return nullptr;
    if (!spendGold(UNIT_COST)) return nullptr;
    Unit* u = m_slots[i];
    m_slots[i] = nullptr;
    emit shopRefreshed(); // update display
    return u;
}

bool Shop::upgradePopCap() {
    if (m_popCap >= MAX_POP_CAP) {
        emit message(QString::fromUtf8("人口已达上限！"));
        return false;
    }
    if (!spendGold(LEVEL_UP_COST)) return false;
    ++m_popCap;
    emit popCapChanged(m_popCap);
    return true;
}

RoundRewardInfo Shop::resolveRound(bool playerWon) {
    RoundRewardInfo info;
    info.playerWon = playerWon;
    info.roundBefore = m_round;
    info.goldBefore = m_gold;
    const int hpBefore = m_hp;

    int baseGold = playerWon ? GOLD_WIN : GOLD_LOSE;

    // Streak bonus (Phase 4)
    int streak = playerWon ? m_winStreak : m_lossStreak;
    int streakBonus = (streak >= 5) ? 2 : (streak >= 3) ? 1 : 0;

    // Round bonus (capped)
    int roundBonus = qMin(m_round, 5) * ROUND_BONUS;

    // Interest (Phase 4): every 10 gold -> +1, max 5
    int interest = qMin(m_gold / INTEREST_DIV, INTEREST_MAX);

    int total = baseGold + streakBonus + roundBonus + interest;
    m_gold += total;
    emit goldChanged(m_gold);

    // Equipment drop on win
    if (playerWon) {
        std::uniform_int_distribution<int> d100(1, 100);
        if (d100(rng()) <= 40) { // 40% chance
            Equipment eq = randomEquip();
            if (m_equipPool.size() < EQUIP_POOL_MAX) {
                m_equipPool.append(eq);
                info.detail += QString::fromUtf8("获得装备：%1").arg(eq.name());
                emit equipPoolChanged();
            }
        }
        ++m_winStreak; m_lossStreak = 0;
    } else {
        // HP loss: more damage at higher rounds
        int dmg = 2 + m_round;
        m_hp = qMax(0, m_hp - dmg);
        emit hpChanged(m_hp);
        ++m_lossStreak; m_winStreak = 0;
    }

    ++m_round;
    emit roundChanged(m_round);

    QString msg = playerWon
        ? QString::fromUtf8("胜利！获得 %1 金币（连胜奖励 +%2, 利息 +%3）").arg(total).arg(streakBonus).arg(interest)
        : QString::fromUtf8("失败！扣除 %1 血量，获得 %2 金币").arg(2+m_round-1).arg(total);

    if (m_round > 1 && (m_round - 1) % 10 == 0) {
        std::uniform_int_distribution<int> eventDist(0, 2);
        int event = eventDist(rng());
        if (event == 0) {
            m_gold += 6;
            emit goldChanged(m_gold);
            msg += QString::fromUtf8("\n随机事件：发现宝箱，额外获得 6 金币。");
            if (!info.detail.isEmpty()) info.detail += QString::fromUtf8("\n");
            info.detail += QString::fromUtf8("随机事件：发现宝箱，额外 +6 金币");
        } else if (event == 1) {
            if (m_equipPool.size() < EQUIP_POOL_MAX) {
                m_equipPool.append(randomEquip());
                const QString eqName = m_equipPool.last().name();
                emit equipPoolChanged();
                msg += QString::fromUtf8("\n随机事件：击败精英怪，获得一件装备。");
                if (!info.detail.isEmpty()) info.detail += QString::fromUtf8("\n");
                info.detail += QString::fromUtf8("随机事件：获得装备 %1").arg(eqName);
            } else {
                m_gold += 3;
                emit goldChanged(m_gold);
                msg += QString::fromUtf8("\n随机事件：装备栏已满，精英奖励改为 3 金币。");
                if (!info.detail.isEmpty()) info.detail += QString::fromUtf8("\n");
                info.detail += QString::fromUtf8("装备栏已满，精英奖励改为 +3 金币");
            }
        } else {
            m_hp = qMin(INIT_HP, m_hp + 8);
            emit hpChanged(m_hp);
            msg += QString::fromUtf8("\n随机事件：营地休整，恢复 8 点生命。");
            if (!info.detail.isEmpty()) info.detail += QString::fromUtf8("\n");
            info.detail += QString::fromUtf8("随机事件：营地休整，恢复 8 点生命");
        }
    }

    emit message(msg);

    forceRefresh();
    info.goldAfter = m_gold;
    info.goldGained = info.goldAfter - info.goldBefore;
    info.hpLost = qMax(0, hpBefore - m_hp);
    return info;
}

void Shop::populateShop() {
    QStringList types = UnitFactory::allTypes();
    std::uniform_int_distribution<int> d(0, static_cast<int>(types.size()-1));
    for (int i = 0; i < SHOP_SLOTS; ++i)
        m_slots[i] = UnitFactory::create(types[d(rng())]);
}

Equipment Shop::randomEquip() {
    static QVector<EquipType> equipBag;
    if (equipBag.isEmpty()) {
        equipBag = {
            EquipType::IronSword,
            EquipType::ChainMail,
            EquipType::SpeedGloves,
            EquipType::BlueCrystal
        };
        std::shuffle(equipBag.begin(), equipBag.end(), rng());
    }

    const EquipType type = equipBag.takeLast();
    return Equipment{type};
}

Equipment Shop::takeEquip(int i) {
    if (i < 0 || i >= m_equipPool.size()) return Equipment{};
    Equipment eq = m_equipPool[i];
    m_equipPool.removeAt(i);
    emit equipPoolChanged();
    return eq;
}
