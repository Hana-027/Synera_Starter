#pragma once
#include "entity/unit.h"

// Priest: Healer trait. Skill "圣光术" – heals all friendly units for 150 HP.
class Priest : public Unit {
public:
    Priest();
    void    castSkill(QVector<Unit*>& all, Board& board) override;
    QString skillName()        const override;
    QString skillDescription() const override;
    Unit*   clone()            const override;
};
