#pragma once
#include <QString>

enum class EquipType {//装备类型枚举，定义所有装备种类
    None = 0,
    // Basic
    IronSword,    // ATK +15
    ChainMail,    // HP  +150
    SpeedGloves,  // attackCD x 0.80 (20% faster)
    BlueCrystal,  // maxMana -30
    // Advanced – Phase 4 synthesis
    SoulArmor,    // IronSword + ChainMail  -> ATK+10, HP+100
    BloodBlade,   // IronSword + SpeedGloves -> ATK+20, lifesteal 20%
    FrostCrystal, // SpeedGloves + BlueCrystal -> maxMana-20, CD x0.90
};

struct Equipment {//装备结构体，描述一件具体装备的属性
    EquipType type{EquipType::None};

    bool     isValid()         const { return type != EquipType::None; }//判断装备有效性
    //装备属性
    bool     isAdvanced()      const;//判断是否是高级装备
    QString  name()            const;//返回中文装备名
    QString  description()     const;//返回装备说明
    int      atkBonus()        const;//返回攻击力加成
    int      hpBonus()         const;//返回生命值加成
    int      maxManaReduction()const;//返回最大法力减少值
    float    attackCdMult()    const;//返回攻击冷却倍率
    bool     hasLifesteal()    const;//判断是否带吸血效果

    //装备合成，判断两件装备能否合成为高级装备
    //a：第一件装备类型   b：第二件装备类型   out：如果能合成，输出合成后的装备类型
    static bool canSynthesize(EquipType a, EquipType b, EquipType& out);
};
