#pragma once
#include "entity/unit.h"

// Archer: Ranger trait. Skill "齐射" – 3 arrows to random enemies.
class Archer : public Unit {
public:
    Archer();
    void    castSkill(QVector<Unit*>& all, Board& board) override;
    QString skillName()        const override;
    QString skillDescription() const override;
    Unit*   clone()            const override;
};
