/*这个文件是核心中的核心，定义游戏总控制类 Game。

Game 负责连接：

棋盘 Board
商店 Shop
战斗 Combat
羁绊 Synergy
GUI 场景 QGraphicsScene
单位图元、格子图元、特效图元*/

#pragma once
#include <QObject>
#include <QList>
#include <QPoint>
#include <QPointF>
#include <QPolygonF>
#include <QTimer>
#include <QJsonObject>
#include <QJsonArray>
#include <unordered_map>
#include "core/board.h"
#include "core/shop.h"
#include "core/combat.h"
#include "core/synergy.h"

class Unit;
class QGraphicsScene;
class GridItem;
class UnitItem;
class EffectItem;
class NetworkManager;

//游戏阶段枚举
enum class GamePhase { Prep, Combat, Resolve };
enum class GameMode { SinglePlayer, LanHost, LanClient };

//Game 连接核心逻辑和 GUI，GUI 调用 Game 的接口，Game 再调用 Board、Shop、Combat 等模块
class Game : public QObject {
    Q_OBJECT

public:
    // 构造
    explicit Game(QObject* parent = nullptr);
    ~Game();//析构

    void initialize();//初始化
    void reset();//重置整局游戏

    //获取场景，GUI 的 QGraphicsView 通过这个函数拿到场景并显示
    QGraphicsScene* scene() const { return m_scene; }

    //阶段控制接口
    GamePhase phase() const { return m_phase; }//获取当前阶段
    int       round() const { return m_shop->round(); }//获取当前回合

    //从准备阶段进入战斗阶段
    void startCombat();   // transition Prep -> Combat

    //经济数据转发
    //让 GUI 可以直接通过 Game 获取状态，而不需要直接访问 Shop 或 Board。
    int  gold()   const { return m_shop->gold(); }
    int  hp()     const { return m_shop->hp(); }
    int  popCap() const { return m_shop->popCap(); }
    int  playerBoardCount() const { return m_board.playerBoardCount(); }
    int  playerWins() const { return m_playerWins; }
    int  playerLosses() const { return m_playerLosses; }
    int  maxRounds() const { return MAX_MATCH_ROUNDS; }
    bool gameFinished() const { return m_gameFinished; }

    //商店、装备、羁绊数据接口
    //给商店 GUI 显示当前商品
    const QVector<Unit*>& shopUnits() const { return m_shop->offeredUnits(); }
    //给装备 GUI 显示装备池
    const QVector<Equipment>& equipPool() const { return m_shop->equipPool(); }
    //给羁绊面板显示当前羁绊数量
    QMap<Trait,int> synergyMap() const { return Synergy::countTraits(m_board.playerBoardUnits()); }

    //GUI 可调用的动作接口
    void buyUnit(int shopSlot);//购买商店单位
    void refreshShop();//刷新商店
    void upgradePopCap();//升级人口
    void equipUnit(int equipPoolIndex, int unitId);//给单位穿装备
    void sellBenchUnit(int benchSlot);//出售备战区单位
    void setPendingEquip(int poolIndex);//选择某件装备，等待点击单位穿戴
    void clearPendingEquip();//取消待装备状态
    void hoverUnit(Unit* unit);//鼠标悬停单位时通知属性面板
    int  pendingEquip() const { return m_pendingEquip; }//获取当前待装备索引
    QPointF unitScenePos(Unit* unit) const;//获取单位在场景中的位置，用于显示属性弹窗

    //拖拽接口
    void handleDragStarted(int unitId, const QPoint& sourceGrid, const QPointF& scenePos);//开始拖拽单位
    void handleDragMoved  (int unitId, const QPoint& sourceGrid, const QPointF& scenePos);//拖动过程中高亮目标格子
    void handleDropCommand(int unitId, const QPoint& sourceGrid, const QPointF& scenePos);//放下单位后判断是否合法并移动

    //读档/存档接口
    bool saveGame(const QString& path);
    bool loadGame(const QString& path);

    //局域网 PvP 接口
    bool startLanHost(quint16 port);
    void joinLanGame(const QString& host, quint16 port);
    void leaveLanGame();
    void setLanReady(bool ready);
    bool isLanConnected() const;
    GameMode gameMode() const { return m_gameMode; }
    bool localLanReady() const { return m_localReady; }
    bool remoteLanReady() const { return m_remoteReady; }

    //给 SaveLoad 访问内部数据
    Board&  board()  { return m_board; }
    Shop*   shop()   { return m_shop; }
    QList<Unit*>& units() { return m_units; }

    friend class SaveLoad;

signals://信号，通知GUI更新
    void phaseChanged(GamePhase phase);
    void goldChanged(int gold);
    void hpChanged(int hp);
    void popCapChanged(int cap);
    void roundChanged(int round);
    void shopRefreshed();
    void equipPoolChanged();
    void synergyChanged();
    void boardChanged();
    void gameOver(bool playerWon);
    void scoreChanged(int wins, int losses);
    void roundResolved(bool playerWon, int round, int goldGained, int hpLost, const QString& detail);
    void unitSelected(Unit* unit);
    void unitHovered(Unit* unit);
    void message(const QString& msg);
    void networkStatusChanged(const QString& status);
    void lanReadyChanged(bool localReady, bool remoteReady);

private slots://槽函数
    void onCombatTick();
    void onUnitClicked(int unitId);
    void onUnitHovered(int unitId);
    void onUnitHoverLeft(int unitId);
    void onNetworkMessage(const QString& type, const QJsonObject& payload);

private:
    //场景构建辅助函数
    void buildScene();
    void syncFromBoard();
    void addUnitToScene(Unit* unit);
    void removeUnitFromScene(Unit* unit);
    void spawnVisualEffects();
    void advanceVisualEffects();
    void clearVisualEffects();
    void clearGridHighlights();
    void finishCombatResolve();

    //坐标转换函数
    QPointF  gridToWorld(int row, int col) const;
    QPoint   worldToGrid(const QPointF& world) const;
    QPolygonF cellHexPolygon(int row, int col) const;

    QPointF  benchSlotToWorld(int slot) const;

    //查找函数
    Unit*     findUnitById(int id) const;
    GridItem* findGridItem(const QPoint& gridPos) const;
    UnitItem* findUnitItem(int unitId) const;

    //拖放验证与应用
    // Positions use (col, row); bench uses (slot, BENCH_ROW)
    static constexpr int BENCH_ROW = 9;//用虚拟第 9 行表示备战区
    bool isBenchPoint(const QPoint& p) const { return p.y() == BENCH_ROW; }//判断目标是不是备战区
    bool canDrop(int unitId, const QPoint& src, const QPoint& dst) const;//判断拖放是否合法
    void applyDrop(int unitId, const QPoint& src, const QPoint& dst);//真正执行单位移动或交换

    //升星相关函数
    void checkStarMerge();//检查是否有三个同名同星单位
    void doMerge(const QString& typeName, int starLevel);//执行三合一升星

    QJsonObject createLocalSnapshot() const;
    QVector<Unit*> createRemoteEnemiesFromSnapshot() const;
    void sendLanSnapshot();
    void startLanCombatIfReady();
    void resetLanReady();

    Board             m_board;
    QList<Unit*>      m_units;    // ALL player-owned units (board + bench)

    Shop*             m_shop;
    Combat*           m_combat;
    GamePhase         m_phase{GamePhase::Prep};
    GameMode          m_gameMode{GameMode::SinglePlayer};
    NetworkManager*   m_network{nullptr};
    bool              m_localReady{false};
    bool              m_remoteReady{false};
    QJsonObject       m_remoteSnapshot;
    bool              m_lanCombat{false};

    // Qt scene
    QGraphicsScene*   m_scene;
    std::vector<GridItem*>  m_gridItems;   // BOARD_ROWS*BOARD_COLS board + BENCH_SIZE bench
    std::vector<UnitItem*>  m_unitItems;
    std::vector<EffectItem*> m_effectItems;
    std::unordered_map<int, UnitItem*> m_unitItemById;

    // Combat timer
    QTimer* m_combatTimer;

    int     m_pendingEquip{-1};
    int     m_playerWins{0};
    int     m_playerLosses{0};
    bool    m_gameFinished{false};
    bool    m_pendingCombatResolve{false};
    bool    m_pendingCombatPlayerWon{false};
    int     m_combatResolveDelayTicks{0};

    // Drag state
    bool    m_dragActive{false};
    int     m_activeUnitId{-1};
    QPoint  m_sourceGrid{-1,-1};

    // Hex render params
    int    m_rows{BOARD_ROWS};
    int    m_cols{BOARD_COLS};
    qreal  m_radius{46.0};
    qreal  m_rowSpacing{69.0};
};
