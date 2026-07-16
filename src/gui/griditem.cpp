#include "gui/griditem.h"
#include <QGraphicsSceneHoverEvent>
#include <QLinearGradient>
#include <QPainter>

//构造函数
GridItem::GridItem(int row, int col, const QPolygonF& polygon, QGraphicsItem* parent)
    : QGraphicsObject(parent)
    , m_row(row), m_col(col)
    , m_polygon(polygon)
    , m_bounds(polygon.boundingRect())
    , m_baseColor(QColor(60, 60, 80))
{
    setAcceptHoverEvents(true);
}

//作用：在格子本体外扩 5 像素，避免描边和光晕被裁剪
QRectF GridItem::boundingRect() const {
    return m_bounds.adjusted(-5, -5, 5, 5);
}

//作用：在格子本体外扩 5 像素，避免描边和光晕被裁剪
void GridItem::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) {
    painter->setRenderHint(QPainter::Antialiasing);

    QColor fill   = m_baseColor;
    QColor border = QColor(86, 104, 150, 220);
    QColor glow   = QColor(255, 212, 122, 0);

    //拖放高亮，作用：如果当前格子是可放置目标，则变成绿色高亮
    if (m_dropActive) {
        fill   = QColor(82, 170, 112);
        border = QColor(132, 255, 170);
        glow   = QColor(132, 255, 170, 95);  
    } else if (m_hoverActive || m_pointerHover) {
        fill = m_baseColor.lighter(135);
        border = QColor(190, 205, 255);
        glow = QColor(155, 180, 255, 65);
    }//悬停高亮，作用：鼠标悬停或逻辑高亮时，格子变亮并显示蓝白边框

    //光晕绘制，作用：如果有光晕透明度，就先画一层粗边框光晕
    if (glow.alpha() > 0) {
        painter->setPen(QPen(glow, 5));
        painter->setBrush(Qt::NoBrush);
        painter->drawPolygon(m_polygon);
    }

    //渐变填充，作用：让棋盘格不是纯色，而是带立体感的渐变。
    QLinearGradient gradient(m_bounds.topLeft(), m_bounds.bottomRight());
    gradient.setColorAt(0.0, fill.lighter(132));
    gradient.setColorAt(0.55, fill);
    gradient.setColorAt(1.0, fill.darker(155));

    //主体六边形，作用：画六边形主体。
    painter->setPen(QPen(border, 2.25));
    painter->setBrush(gradient);
    painter->drawPolygon(m_polygon);

    //顶部高光，作用：稍微上移画一层浅色线，模拟高光边缘。
    painter->setPen(QPen(QColor(255, 255, 255, 58), 1.15));
    painter->setBrush(Qt::NoBrush);
    painter->drawPolygon(m_polygon.translated(0, -1));

    //中心十字，作用：在格子中心画一个小十字和圆点，增强棋盘格定位感。
    const QPointF c = m_bounds.center();
    painter->setPen(QPen(QColor(255, 224, 148, 78), 1.45));
    painter->drawLine(QPointF(c.x() - 8, c.y()), QPointF(c.x() + 8, c.y()));
    painter->drawLine(QPointF(c.x(), c.y() - 8), QPointF(c.x(), c.y() + 8));
    painter->setBrush(QColor(255, 224, 148, 72));
    painter->setPen(Qt::NoPen);
    painter->drawEllipse(c, 2.2, 2.2);

    //悬停边框强化，作用：悬停时再画一层亮边框。
    if (m_hoverActive || m_pointerHover) {
        painter->setPen(QPen(QColor(245, 248, 255), 2.4));
        painter->setBrush(Qt::NoBrush);
        painter->drawPolygon(m_polygon);
    }
}

//状态更新函数
void GridItem::setBaseColor(const QColor& c) { m_baseColor = c; update(); }

//设置基础色并重绘
void GridItem::setHoverActive(bool v) {
    if (m_hoverActive == v) return;
    m_hoverActive = v; update();
}

//避免重复更新，只有状态变化才重绘
void GridItem::setDropActive(bool v) {
    if (m_dropActive == v) return;
    m_dropActive = v; update();
}

//作用：鼠标进入/离开时切换 m_pointerHover
void GridItem::hoverEnterEvent(QGraphicsSceneHoverEvent*) {
    m_pointerHover = true; update();
}

void GridItem::hoverLeaveEvent(QGraphicsSceneHoverEvent*) {
    m_pointerHover = false; update();
}
