#include "entity/priest.h"
#include "core/board.h"

Priest::Priest()
    : Unit("Priest", QString::fromUtf8("祭司"),
           250, 20, 2, 60, 70)
{
    m_camp = Camp::Holy;
    m_traits.append(Trait::Healer);
}

void Priest::castSkill(QVector<Unit*>& all, Board& /*board*/) {
    // Holy Nova: heal all friendly units for 150 HP
    int amount = static_cast<int>(150.0f * m_skillDmgMult);
    for (Unit* u : all)
        if (u && u->isAlive() && u->owner() == m_owner) {
            pushVisualEffect(VisualEffectType::HealBurst, u);
            u->heal(amount);
        }
}

QString Priest::skillName()        const { return QString::fromUtf8("圣光术"); }
QString Priest::skillDescription() const { return QString::fromUtf8("治愈所有友方单位 150 生命值"); }
Unit*   Priest::clone()            const { return new Priest(*this); }
