#pragma once
#include "entity/unit.h"

// Knight: Knight trait. Skill "铁壁" – gains a shield equal to 30% maxHp.
class Knight : public Unit {
public:
    Knight();
    void    castSkill(QVector<Unit*>& all, Board& board) override;
    QString skillName()        const override;
    QString skillDescription() const override;
    Unit*   clone()            const override;
};
