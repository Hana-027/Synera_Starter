#pragma once
#include <QGraphicsObject>
#include <QPolygonF>

class QGraphicsSceneHoverEvent;

class GridItem : public QGraphicsObject {
    Q_OBJECT
public:
    //构造函数
    GridItem(int row, int col, const QPolygonF& polygon, QGraphicsItem* parent = nullptr);

    //接口绘制
    QRectF boundingRect() const override;//返回绘制范围
    void   paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) override;//绘制格子

    //坐标访问
    int    row()     const { return m_row; }
    int    col()     const { return m_col; }
    QPoint gridPos() const { return QPoint(m_col, m_row); }

    //状态设置
    void setBaseColor(const QColor& color);//设置基础颜色
    void setHoverActive(bool v);//逻辑上的悬停高亮
    void setDropActive(bool v);//拖放目标高亮

protected://鼠标悬停事件
    void hoverEnterEvent(QGraphicsSceneHoverEvent*) override;//进入格子
    void hoverLeaveEvent(QGraphicsSceneHoverEvent*) override;//离开格子

private:
    int       m_row, m_col;//行列
    QPolygonF m_polygon;//形状
    QRectF    m_bounds;//边界
    QColor    m_baseColor;//基础颜色
    bool      m_hoverActive{false};//程序设置的高亮
    bool      m_dropActive{false};//拖放时高亮
    bool      m_pointerHover{false};//鼠标真实悬停
};
