/*GameWindow 是整个游戏 GUI 的主窗口，负责：

开始页
加载页
游戏页
主棋盘视图
左侧商店
右侧 HUD / 羁绊 / 单位属性
存档读档
回合结算弹窗
游戏结束弹窗
规则说明弹窗*/
#pragma once
#include <QMainWindow>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGraphicsView>
#include <QPushButton>
#include <QLabel>
#include <QProgressBar>
#include <QStackedWidget>
#include <QTimer>
#include "core/game.h"

class Unit;
class QGraphicsProxyWidget;

#include "gui/hudwidget.h"
#include "gui/shopwidget.h"
#include "gui/synergywidget.h"

class GameWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit GameWindow(QWidget* parent = nullptr);
    ~GameWindow() override;

private slots:
    //作用：响应按钮点击，响应游戏状态信号，显示弹窗或更新 UI
    void onStartNewGame();
    void onStartCombat();
    void onSaveGame();
    void onLoadGame();
    void onResetGame();
    void onGameOver(bool playerWon);
    void showRoundResult(bool playerWon, int round, int goldGained, int hpLost, const QString& detail);
    void onPhaseChanged(GamePhase phase);
    void updateUnitPanel(Unit* unit);
    void showRulesDialog();
    void showLanDialog();
    void onLanReadyClicked();

private:
    //搭建页面
    void setupUI();
    QWidget* createStartPage();
    QWidget* createLoadingPage();
    QWidget* createGamePage();
    void showLoadingPage();
    void showGamePage();
    void advanceLoading();
    void finishStartLoading();
    void updateLoadingFighterPos();
    //控制加载页进度条和角色移动
    void fitBoardView();//让棋盘适配视图
    void applyStyleSheet();//应用全局样式
    //控制单位属性弹窗
    void hideUnitPopup();
    void clearUnitPopupHandle();
    void showUnitPanelNow(Unit* unit);

    Game*           m_game;
    QStackedWidget* m_pages;//页面栈，切换开始页/加载页/游戏页
    //页面
    QWidget*        m_startPage;
    QWidget*        m_loadingPage;
    QWidget*        m_gamePage;
    //游戏视图和组件
    QGraphicsView*  m_view;
    HudWidget*     m_hud;
    ShopWidget*    m_shop;
    SynergyWidget* m_synergy;
    //按钮
    QPushButton*   m_combatBtn;
    QPushButton*   m_saveBtn;
    QPushButton*   m_loadBtn;
    QPushButton*   m_resetBtn;
    QPushButton*   m_rulesBtn;
    QPushButton*   m_lanBtn{nullptr};
    QPushButton*   m_lanReadyBtn{nullptr};
    QLabel*        m_statusLabel;
    //加载页
    QProgressBar*  m_loadingBar{nullptr};
    QLabel*        m_loadingFighter{nullptr};
    QLabel*        m_loadingText{nullptr};
    QTimer*        m_loadingTimer{nullptr};
    QTimer*        m_unitHoverTimer{nullptr};
    Unit*          m_hoverUnit{nullptr};
    int            m_loadingProgress{0};
    //单位 hover，鼠标停留 2 秒后显示单位属性弹窗
    QLabel*        m_unitPanelTitle;
    QLabel*        m_unitPanelStats;
    QGraphicsProxyWidget* m_unitPopup{nullptr};
    int            m_unitPopupUnitId{-1};
};
