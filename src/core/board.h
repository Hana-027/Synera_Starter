#pragma once
#include <QHash>
#include <QPoint>
#include <QVector>
#include "entity/unit.h"
#include "core/constants.h"

class Board {
public:
    //棋盘尺寸
    static constexpr int ROWS       = BOARD_ROWS;
    static constexpr int COLS       = BOARD_COLS;
    static constexpr int BENCH      = BENCH_SIZE;

    //构造函数
    Board();

    //棋盘操作
    bool   addUnit(Unit* unit, const QPoint& pos);//放单位
    void   removeUnit(Unit* unit);//移除单位
    Unit*  getUnitAt(const QPoint& pos) const;//获取单位
    bool   hasUnitAt(const QPoint& pos) const;//判断是否有单位

    //棋盘位置判断
    bool   isValidPosition(const QPoint& pos)  const;//判断坐标是否在棋盘范围内
    //判断位置是否属于玩家半场
    bool   isPlayerHalf(const QPoint& pos)      const { return pos.y() >= PLAYER_ROW; }
    //判断位置是否属于敌方半场
    bool   isEnemyHalf(const QPoint& pos)       const { return pos.y() >= 0 && pos.y() < PLAYER_ROW; }

    //查询单位位置，查询某个单位在棋盘上的坐标
    QPoint positionOf(Unit* unit)               const; 

    //查询棋盘单位列表
    QVector<Unit*> allBoardUnits()              const;//返回棋盘上的所有单位
    QVector<Unit*> playerBoardUnits()           const;//返回玩家棋盘单位
    QVector<Unit*> enemyBoardUnits()            const;//返回敌方棋盘单位
    int            playerBoardCount()           const;//统计玩家上场单位数量，用于人口限制

    //备战区操作
    bool  addToBench(Unit* unit, int slot = -1); //把单位放入备战区
    void  removeFromBench(Unit* unit);//从备战区移除单位
    Unit* getAtBench(int slot)                  const;//获取某个备战区槽位的单位
    bool  hasBenchAt(int slot)                  const { return getAtBench(slot) != nullptr; }//判断某个备战区槽位是否有单位
    bool  isBenchFull()                         const;//判断备战区是否满
    int   benchSlotOf(Unit* unit)               const;//查询单位在哪个备战区槽位
    QVector<Unit*> allBenchUnits()              const;//返回所有备战区单位

    //综合查询和清理
    bool  isOnBoard(Unit* unit)                 const;//判断单位是否在棋盘上
    bool  isOnBench(Unit* unit)                 const;//判断单位是否在备战区
    void  clearBoard();         //只清空棋盘
    void  clearAll();           //清空棋盘和备战区

private:
    //坐标转换函数，把二维坐标 (x, y) 转换成一维数组下标
    int indexOf(const QPoint& pos) const { return pos.y() * COLS + pos.x(); }

    QVector<Unit*>         m_cells;  //棋盘格子数组
    QVector<Unit*>         m_bench;  //备战区数组
    QHash<Unit*, QPoint>   m_boardPos;   //记录单位对应的棋盘位置
    QHash<Unit*, int>      m_benchSlot;  //记录单位对应的备战区槽位
};
