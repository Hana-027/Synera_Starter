#pragma once
#include <QWidget>
#include <QVBoxLayout>
#include <QLabel>
#include "core/game.h"

class SynergyWidget : public QWidget {
    Q_OBJECT
public:
    //构造函数
    explicit SynergyWidget(Game* game, QWidget* parent = nullptr);

public slots:
    //刷新
    void refresh();

private:
    Game*    m_game;
    QLabel*  m_titleLabel;//标题
    QVector<QLabel*> m_lines;//最多显示若干条羁绊
    QVBoxLayout* m_layout;//整体布局
    QVBoxLayout* m_linesLayout;//羁绊行布局
};
