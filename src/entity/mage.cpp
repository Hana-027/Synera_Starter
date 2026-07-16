#include "entity/mage.h"
#include "core/board.h"
#include "core/constants.h"

Mage::Mage()
    : Unit("Mage", QString::fromUtf8("法师"),
           300, 30, 4, 60, 60)
{
    m_camp = Camp::Arcane;
    m_traits.append(Trait::Mage);
}

void Mage::castSkill(QVector<Unit*>& all, Board& /*board*/) {
    // Frostbolt: 150 * skillDmgMult damage + 3s stun on nearest enemy
    Unit* tgt = m_target;
    if (!tgt || !tgt->isAlive()) {
        // fallback: find nearest enemy
        double best = 1e18;
        for (Unit* u : all) {
            if (!u || !u->isAlive() || u->owner() == m_owner) continue;
            double dx = u->position().x() - m_pos.x();
            double dy = u->position().y() - m_pos.y();
            double d  = dx*dx + dy*dy;
            if (d < best) { best = d; tgt = u; }
        }
    }
    if (!tgt) return;
    int dmg = static_cast<int>(150.0f * m_skillDmgMult);
    pushVisualEffect(VisualEffectType::Frost, tgt);
    tgt->takeDamage(dmg);
    tgt->stun(FPS * 3); // 3 seconds stun
}

QString Mage::skillName()        const { return QString::fromUtf8("寒冰箭"); }
QString Mage::skillDescription() const { return QString::fromUtf8("对目标造成 150 伤害并眩晕 3 秒"); }
Unit*   Mage::clone()            const { return new Mage(*this); }
