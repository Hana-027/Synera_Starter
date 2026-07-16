#pragma once
#include <QVector>
#include <QMap>
#include <QString>
#include "entity/unit.h"

struct SynergyEffect {
    Trait   trait;//羁绊类型
    int     threshold; //触发所需数量
    QString name;//羁绊显示名称
    QString description;//羁绊效果说明
};

class Synergy {
public:
    //统计羁绊数量
    static QMap<Trait, int> countTraits(const QVector<Unit*>& boardUnits);

    //战斗开始前给满足羁绊条件的单位添加效果
    static void applyBuffs(QVector<Unit*>& all);

    //获取所有羁绊规则
    static QVector<SynergyEffect> allEffects();

    //羁绊名称转换，把 Trait 枚举转换成中文名字
    static QString traitName(Trait t);
};
