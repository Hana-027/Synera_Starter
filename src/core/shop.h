#pragma once
#include <QObject>
#include <QVector>
#include <QString>
#include "core/constants.h"
#include "core/equipment.h"
#include "entity/unit.h"

//告诉编译器存在 SaveLoad 类，后面 Shop 会把 SaveLoad 设为友元，让存档系统能访问私有数据
class SaveLoad;

// 回合奖励信息
struct RoundRewardInfo {
    bool playerWon{false};//玩家是否胜利
    int roundBefore{1};//结算前是第几轮
    int goldBefore{0};//结算前金币
    int goldAfter{0};//结算后金币
    int goldGained{0};//本轮获得金币
    int hpLost{0};//本轮损失生命
    QString detail;//额外信息，例如获得装备
};

class Shop : public QObject {
    Q_OBJECT
    friend class SaveLoad;//允许读档
public:
    //构造时初始化商店槽位并生成商店单位
    explicit Shop(QObject* parent = nullptr);
    ~Shop();//析构时释放商店中未购买的单位

    //经济状态读取
    int  gold()          const { return m_gold; }
    int  hp()            const { return m_hp; }
    int  popCap()        const { return m_popCap; }
    int  round()         const { return m_round; }
    int  winStreak()     const { return m_winStreak; }
    int  lossStreak()    const { return m_lossStreak; }

    //经济状态修改
    void setGold(int g)  { m_gold = g; emit goldChanged(m_gold); }
    void setHp(int h)    { m_hp = h; emit hpChanged(m_hp); }
    void setPopCap(int c){ m_popCap = c; emit popCapChanged(m_popCap); }
    void setRound(int r) { m_round = r; emit roundChanged(m_round); }
    void addGold(int g)  { m_gold += g; emit goldChanged(m_gold); }
    void resetEconomy(); // new game / full reset
    bool spendGold(int g);  // returns false if insufficient

    //商店槽位接口
    const QVector<Unit*>& offeredUnits()       const { return m_slots; }
    Unit*                 slotUnit(int i)      const;
    bool                  refreshShop();             // costs REFRESH_COST gold
    void                  forceRefresh();            // free (called after round)

    //购买单位接口
    Unit* buySlot(int i); // removes from shop, caller owns pointer; returns nullptr if can't afford

    //人口升级接口
    bool  upgradePopCap();  // costs LEVEL_UP_COST gold

    //回合结算与装备池接口
    RoundRewardInfo resolveRound(bool playerWon);    // award gold, advance round
    int   equipPoolSize()                  const { return m_equipPool.size(); }
    const QVector<Equipment>& equipPool()  const { return m_equipPool; }
    Equipment takeEquip(int i);

signals://信号，通知 GUI 更新显示
    void goldChanged(int gold);
    void hpChanged(int hp);
    void popCapChanged(int cap);
    void shopRefreshed();
    void roundChanged(int round);
    void equipPoolChanged();
    void message(const QString& msg);

private:
    void populateShop();//随机生成商店单位
    Equipment randomEquip();//随机生成装备掉落

    int m_gold{INIT_GOLD};
    int m_hp{INIT_HP};
    int m_popCap{INIT_POP_CAP};
    int m_round{1};
    int m_winStreak{0};
    int m_lossStreak{0};

    QVector<Unit*> m_slots;      // SHOP_SLOTS items, nullptr = empty
    QVector<Equipment> m_equipPool;
};
