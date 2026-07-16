#pragma once
#include <QObject>
#include <QVector>
#include <QPair>
#include "core/board.h"
#include "entity/unit.h"
#include "core/synergy.h"

//战斗结果枚举
enum class CombatResult { Ongoing, PlayerWon, PlayerLost };

class Combat : public QObject {
    Q_OBJECT// 让它可以使用 Qt 的信号槽机制
public:
    explicit Combat(QObject* parent = nullptr);//构造函数，初始化战斗对象
    ~Combat() override;//析构函数，释放战斗中生成的敌方单位

    //战斗准备
    void prepare(Board& board, int roundNumber);
    void preparePvP(Board& board, const QVector<Unit*>& remoteUnits);

    //重置和恢复
    void reset();//清空当前战斗状态
    void restore(const QVector<Unit*>& playerUnits, const QVector<Unit*>& enemyUnits, bool running = true);//从存档中恢复战斗状态，用于读档后继续战斗

    //每次调用推进一帧战斗
    CombatResult tick(Board& board);

    //战斗状态查询
    bool isRunning() const { return m_running; }

    //获取所有战斗单位
    const QVector<Unit*>& allUnits() const { return m_allUnits; }

    //战斗结束清理
    void cleanup(Board& board);

signals:
    //战斗消息信号
    void combatMessage(const QString& msg);

private:
    //敌人生成函数
    void spawnEnemies(Board& board, int roundNumber);//根据回合数在敌方半场生成敌人
    Unit* makeEnemy(const QString& type, int round);//根据单位类型创建敌方单位，并根据回合进行强化

    QVector<Unit*> m_allUnits; //所有参战单位，玩家单位不由 Combat 拥有，敌人单位由 Combat 拥有
    QVector<Unit*> m_enemyOwned; //Combat 创建并负责删除的敌人单位
    QVector<QPair<Unit*, QPoint>> m_playerStartPositions;//记录玩家单位战斗开始前的位置
    bool m_running{false};//战斗是否进行中
    int  m_frameCount{0};//战斗帧计数
};
