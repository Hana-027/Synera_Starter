#pragma once
#include "entity/unit.h"

// Mage: Mage trait. Skill "寒冰箭" – single target damage + 3s stun.
class Mage : public Unit {
public:
    Mage();
    void    castSkill(QVector<Unit*>& all, Board& board) override;
    QString skillName()        const override;
    QString skillDescription() const override;
    Unit*   clone()            const override;
};
