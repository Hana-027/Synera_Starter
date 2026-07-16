#pragma once
#include <QWidget>
#include <QPushButton>
#include <QToolButton>
#include <QLabel>
#include <QVector>
#include <QPoint>
#include "core/game.h"

class QGridLayout;

class ShopWidget : public QWidget {
    Q_OBJECT
public:
    //构造函数
    explicit ShopWidget(Game* game, QWidget* parent = nullptr);

public slots:
    //刷新
    void refreshDisplay();

protected:
    //事件过滤：监听商店按钮 hover，监听装备按钮鼠标拖拽
    bool eventFilter(QObject* watched, QEvent* event) override;

private slots:
    //买单位槽函数，点击商店某个可见槽位后购买对应单位
    void onBuyClicked(int visibleSlot);

private:
    Game*              m_game;
    QVector<QPushButton*> m_slotBtns;//商店里的按钮
    QVector<QVector<int>> m_visibleSlotGroups;//把同类型单位聚合显示，一个按钮可能代表多个同类型库存
    QLabel*            m_equipTitle;//装备区标题
    QVector<QToolButton*> m_equipBtns;//按钮
    QVector<int>       m_equipPoolIndexByDisplay;//显示槽位到真实装备池索引的映射
    QVector<EquipType> m_equipTypeByDisplay;//显示槽位到装备类型的映射
    QGridLayout*       m_equipLayout{nullptr};
    QLabel*            m_equipInfoTitle{nullptr};
    QLabel*            m_equipInfoText{nullptr};//装备网格和装备说明区
    int                m_dragEquipSlot{-1};
    QPoint             m_dragStartPos;//记录装备拖拽起点
};
