#pragma once

#include <QGraphicsObject>
#include <QColor>
#include <QPointF>

class EffectItem : public QGraphicsObject {
public:
    enum class Type {
        Arrow,//游侠箭矢
        Frost,//法师寒冰弹
        Holy,//圣光类投射物
        HealBurst,//治疗扩散光圈
        CastWarrior,
        CastMage,
        CastRanger,
        CastKnight,
        CastHealer,
        CastAssassin
    };
    //构造函数
    EffectItem(Type type, const QPointF& start, const QPointF& end, QGraphicsItem* parent = nullptr);
    //接口
    QRectF boundingRect() const override;//告诉Qt这个图元占用的矩形范围
    void paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) override;//绘制特效
    bool advanceFrame();//每帧推进特效年龄

private:
    Type m_type;//特效类型
    QPointF m_start;//起点
    QPointF m_end;//终点
    int m_age{0};//当前播放了多少帧
    int m_life{18};//总生命周期默认18帧
};
