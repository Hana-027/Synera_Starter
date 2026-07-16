#include "entity/knight.h"
#include "core/board.h"

Knight::Knight()
    : Unit("Knight", QString::fromUtf8("骑士"),
           600, 25, 1, 80, 65)
{
    m_camp = Camp::Empire;
    m_traits.append(Trait::Knight);
}

void Knight::castSkill(QVector<Unit*>& all, Board& /*board*/) {
    // Ironclad: grant self a shield equal to 30% maxHp; also buff nearby allies
    addShield(static_cast<int>(m_maxHp * 0.30f));

    // Also grant 10% shield to adjacent friendly units
    for (Unit* u : all) {
        if (!u || !u->isAlive()) continue;
        if (u->owner() != m_owner || u == this) continue;
        double dx = u->position().x() - m_pos.x();
        double dy = u->position().y() - m_pos.y();
        if (dx*dx + dy*dy <= 4.0) // within 2 cells
            u->addShield(static_cast<int>(u->maxHp() * 0.10f));
    }
}

QString Knight::skillName()        const { return QString::fromUtf8("铁壁"); }
QString Knight::skillDescription() const { return QString::fromUtf8("获得 30% 最大生命值的护盾，周围友军获得 10% 护盾"); }
Unit*   Knight::clone()            const { return new Knight(*this); }
