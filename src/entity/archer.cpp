#include "entity/archer.h"
#include "core/board.h"
#include <algorithm>
#include <random>

Archer::Archer()
    : Unit("Archer", QString::fromUtf8("游侠"),
           350, 35, 3, 50, 55)
{
    m_camp = Camp::Wild;
    m_traits.append(Trait::Ranger);
}

void Archer::castSkill(QVector<Unit*>& all, Board& /*board*/) {
    // Volley: fires 3 arrows at random alive enemies; each deals ATK * skillDmgMult
    QVector<Unit*> enemies;
    for (Unit* u : all)
        if (u && u->isAlive() && u->owner() != m_owner)
            enemies.append(u);
    if (enemies.isEmpty()) return;

    static std::mt19937 rng(std::random_device{}());
    int dmg = static_cast<int>(m_atk * m_skillDmgMult);
    for (int i = 0; i < 3; ++i) {
        std::uniform_int_distribution<int> dist(0, static_cast<int>(enemies.size())-1);
        Unit* target = enemies[dist(rng)];
        if (target && target->isAlive()) {
            pushVisualEffect(VisualEffectType::Arrow, target);
            target->takeDamage(dmg);
        }
    }
}

QString Archer::skillName()        const { return QString::fromUtf8("齐射"); }
QString Archer::skillDescription() const { return QString::fromUtf8("向随机敌人连发 3 支箭，每支造成攻击力伤害"); }
Unit*   Archer::clone()            const { return new Archer(*this); }
