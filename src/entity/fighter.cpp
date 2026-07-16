#include "entity/fighter.h"
#include "core/board.h"
#include <QtMath>

Fighter::Fighter()
    : Unit("Fighter", QString::fromUtf8("战士"),
           500, 40, 1, 60, 60)
{
    m_camp = Camp::Empire;
    m_traits.append(Trait::Warrior);
}

void Fighter::castSkill(QVector<Unit*>& all, Board& /*board*/) {
    // Whirlwind: deal ATK * 2 * skillDmgMult to all adjacent enemies
    int dmg = static_cast<int>(m_atk * 2.0f * m_skillDmgMult);
    for (Unit* u : all) {
        if (!u || !u->isAlive()) continue;
        if (u->owner() == m_owner) continue;
        double dx = u->position().x() - m_pos.x();
        double dy = u->position().y() - m_pos.y();
        if (qSqrt(dx*dx + dy*dy) <= 1.5)
            u->takeDamage(dmg);
    }
}

QString Fighter::skillName()        const { return QString::fromUtf8("旋风斩"); }
QString Fighter::skillDescription() const { return QString::fromUtf8("对周围所有敌人造成 2 倍攻击力伤害"); }
Unit*   Fighter::clone()            const { return new Fighter(*this); }
