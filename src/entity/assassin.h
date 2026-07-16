#pragma once
#include "entity/unit.h"

// Assassin: Assassin trait. Skill "暗影打击" – teleport to farthest enemy, deal 3x ATK.
class Assassin : public Unit {
public:
    Assassin();
    void    castSkill(QVector<Unit*>& all, Board& board) override;
    QString skillName()        const override;
    QString skillDescription() const override;
    Unit*   clone()            const override;
};
