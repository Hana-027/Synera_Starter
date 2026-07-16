#pragma once
#include <QString>
#include <QPoint>
#include <QVector>
#include <QJsonObject>
#include <QtGlobal>
#include "core/equipment.h"

enum class Owner     { PlayerCtrl, EnemyCtrl };//控制归属
enum class UnitState { Idle, Moving, Attacking, Casting, Dead };//单位状态枚举
enum class Trait     { Warrior, Mage, Ranger, Knight, Healer, Assassin };//羁绊类型
enum class Camp      { Empire, Arcane, Wild, Holy, Shadow };//阵营

//视觉特效类型
enum class VisualEffectType {
    Arrow,
    Frost,
    Holy,
    HealBurst,
    CastWarrior,
    CastMage,
    CastRanger,
    CastKnight,
    CastHealer,
    CastAssassin
};

// 视觉特效事件
struct VisualEffectEvent {
    VisualEffectType type;//特效类型
    int sourceId{-1};//来源单位 ID
    int targetId{-1};//目标单位 ID
};

class Board;

class Unit {
    static int s_nextId;//用于给每个单位分配唯一 ID
protected:
    // 基础身份信息
    int          m_id;//单位唯一 ID
    QString      m_typeName;   //类型名  
    QString      m_displayName;//显示名
    Owner        m_owner{Owner::PlayerCtrl};//玩家或敌方
    Camp         m_camp{Camp::Empire};//阵营
    int          m_starLevel{1};//星级
    QVector<Trait> m_traits;//羁绊标签列表

    //基础属性
    int m_baseHp, m_baseAtk, m_baseRange, m_baseMaxMana;
    int m_baseAttackCd;  // frames

    //实时属性
    int m_maxHp, m_hp;
    int m_atk;
    int m_range;
    int m_maxMana, m_mana;
    int m_attackCd;

    //战斗运行时状态
    UnitState       m_state{UnitState::Idle};
    QPoint          m_pos{-1, -1};
    Unit*           m_target{nullptr}; // non-owning
    QVector<QPoint> m_path;
    int             m_attackTimer{0};
    int             m_moveTimer{0};
    int             m_stunTimer{0};
    int             m_shieldHp{0};
    float           m_doubleAttackChance{0.f};
    float           m_critChance{0.f};
    float           m_lifestealRatio{0.f};

    //技能伤害倍率
    float           m_skillDmgMult{1.0f};

    //回血效果
    int             m_regenTimer{0};
    int             m_regenAmount{0};  // HP per 3s tick

    //装备槽
    Equipment m_equip[2];

    //添加视觉特效事件
    void pushVisualEffect(VisualEffectType type, const Unit* target);

public:
    //构造与析构
    Unit(const QString& typeName, const QString& displayName,
         int hp, int atk, int range, int maxMana, int attackCd);
    virtual ~Unit() = default;

    //多态接口
    virtual void    castSkill(QVector<Unit*>& all, Board& board) = 0;
    virtual QString skillName()        const = 0;
    virtual QString skillDescription() const = 0;
    virtual Unit*   clone()            const = 0;

    //战斗更新接口
    void updateCombat(QVector<Unit*>& all, Board& board);

    //生命和法力操作
    void takeDamage(int dmg);
    void heal(int amount);
    void gainMana(int amount);
    void resetForCombat();     // restore HP/mana, clear timers
    void recalcStats();        // reapply equip bonuses from base stats

    //装备接口
    bool canEquip()                   const;
    bool applyEquip(const Equipment& e);  // false if no slot
    void removeEquip(int slot);
    void trySynthesize();             // combine slot0+slot1 if possible

    //设置函数
    void setOwner(Owner o)       { m_owner = o; }
    void setCamp(Camp c)         { m_camp = c; }
    void setStarLevel(int s);
    void setPos(QPoint p)        { m_pos = p; }
    void setState(UnitState s)   { m_state = s; }
    void stun(int frames)        { m_stunTimer = frames; }
    void addShield(int hp)       { m_shieldHp += hp; }
    //Buff 设置函数
    void setDoubleAttackChance(float v) { m_doubleAttackChance = qBound(0.0f, v, 1.0f); }
    void setCritChance(float v)         { m_critChance = qBound(0.0f, v, 1.0f); }
    void setLifesteal(float r)          { m_lifestealRatio = r; }
    void setSkillDmgMult(float f);
    void setRegen(int hpPerTick) { m_regenAmount = hpPerTick; }
    //读档/恢复用设置函数
    void setHp(int hp)           { m_hp = hp; }
    void setMana(int m)          { m_mana = m; }
    void setPosition(const QPoint& p) { m_pos = p; } // alias
    void applyFlatHpBonus(int bonus);  // synergy / combat-start buffs

    //获取函数
    int            id()          const { return m_id; }
    QString        typeName()    const { return m_typeName; }
    QString        displayName() const { return m_displayName; }
    QString        name()        const { return m_displayName; } // compat alias
    Owner          owner()       const { return m_owner; }
    Camp           camp()        const { return m_camp; }
    QString        campName()    const;
    QString        buffSummary() const;
    int            starLevel()   const { return m_starLevel; }
    const QVector<Trait>& traits() const { return m_traits; }
    bool           hasTrait(Trait t) const { return m_traits.contains(t); }
    int            hp()          const { return m_hp; }
    int            maxHp()       const { return m_maxHp; }
    int            atk()         const { return m_atk; }
    int            range()       const { return m_range; }
    int            mana()        const { return m_mana; }
    int            maxMana()     const { return m_maxMana; }
    //状态与装备获取函数
    UnitState      state()       const { return m_state; }
    QPoint         position()    const { return m_pos; }
    Unit*          target()      const { return m_target; }
    const Equipment& equip(int i) const { return m_equip[i]; }
    int            equipSlots()  const { return m_starLevel >= 2 ? 2 : 1; }
    bool           isAlive()     const { return m_state != UnitState::Dead && m_hp > 0; }
    float          skillDmgMult()const { return m_skillDmgMult; }
    QVector<VisualEffectEvent> takeVisualEffects();

    //序列化接口
    QJsonObject toJson() const;

private:
    //战斗辅助函数
    Unit* findTarget(const QVector<Unit*>& all)            const;
    bool  inAttackRange(const Unit* t)                     const;
    QVector<QPoint> bfsPath(QPoint from, QPoint goal,
                            const Board& board,
                            const QVector<Unit*>& all)     const;
    void  stepMove(Board& board, const QVector<Unit*>& all);
    void  doAttack(Unit* t);
    //视觉特效事件列表
    QVector<VisualEffectEvent> m_visualEffects;
};
