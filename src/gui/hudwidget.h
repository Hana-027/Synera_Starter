#pragma once
#include <QWidget>
#include <QLabel>
#include <QVBoxLayout>
#include "core/game.h"

class HudWidget : public QWidget {
    Q_OBJECT
public:
    //构造函数，接收核心游戏对象 Game*，从中读取数据并监听信号
    explicit HudWidget(Game* game, QWidget* parent = nullptr);

public slots:
    //刷新槽函数，作用：当游戏状态变化时刷新界面文字
    void refresh();

private:
    Game*   m_game;//游戏来源
    QLabel* m_hpLabel;
    QLabel* m_goldLabel;
    QLabel* m_popLabel;
    QLabel* m_roundLabel;
    QLabel* m_scoreLabel;
    QLabel* m_phaseLabel;
    QLabel* m_msgLabel;//各个状态
};
