#pragma once
#include "entity/unit.h"

// Fighter: Warrior trait. Skill "旋风斩" – AOE damage to all adjacent enemies.
class Fighter : public Unit {
public:
    Fighter();//构造战士，设置基础属性、阵营、羁绊
    void    castSkill(QVector<Unit*>& all, Board& board) override;//实现旋风斩
    QString skillName()        const override;//返回 "旋风斩"
    QString skillDescription() const override;//返回技能说明
    Unit*   clone()            const override;//复制一个战士对象
};
