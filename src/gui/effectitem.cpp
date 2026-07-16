#include "gui/effectitem.h"

#include <QPainter>
#include <QPainterPath>
#include <QStyleOptionGraphicsItem>
#include <QtMath>

namespace {//匿名命名空间
    //作用：里面的结构体和辅助函数只在当前 .cpp 文件内部可见，避免污染全局命名空间。
//保存施法特效的配色和形状参数
struct CastPalette {
    QColor outer;//外圈颜色
    QColor glow;//柔光颜色
    QColor core;//中心核心颜色
    QColor accent;//强调色
    int rays;//放射线数量
    qreal spin;//旋转速度/角度方向
};

//判断当前特效是否属于“施法类特效”。施法类特效和普通飞行弹道特效的画法不同
bool isCastEffect(EffectItem::Type type) {
    switch (type) {
    case EffectItem::Type::CastWarrior:
    case EffectItem::Type::CastMage:
    case EffectItem::Type::CastRanger:
    case EffectItem::Type::CastKnight:
    case EffectItem::Type::CastHealer:
    case EffectItem::Type::CastAssassin:
        return true;
    default:
        return false;
    }
}

//作用：根据职业类型返回不同颜色方案
CastPalette castPalette(EffectItem::Type type, qreal fade, qreal pulse) {
    const int strong = static_cast<int>(215 * fade);
    const int soft = static_cast<int>(90 * fade);
    const int coreAlpha = static_cast<int>(195 * pulse * fade);
    switch (type) {
    case EffectItem::Type::CastWarrior:
        return {QColor(255, 105, 45, strong), QColor(255, 185, 70, soft), QColor(255, 245, 190, coreAlpha), QColor(255, 215, 95, strong), 10, 145.0};
    case EffectItem::Type::CastMage:
        return {QColor(90, 190, 255, strong), QColor(60, 145, 255, soft), QColor(235, 250, 255, coreAlpha), QColor(155, 230, 255, strong), 6, -70.0};
    case EffectItem::Type::CastRanger:
        return {QColor(100, 255, 150, strong), QColor(60, 210, 110, soft), QColor(230, 255, 220, coreAlpha), QColor(170, 255, 120, strong), 8, 95.0};
    case EffectItem::Type::CastKnight:
        return {QColor(255, 225, 100, strong), QColor(85, 150, 255, soft), QColor(255, 255, 225, coreAlpha), QColor(120, 190, 255, strong), 6, 35.0};
    case EffectItem::Type::CastHealer:
        return {QColor(255, 235, 120, strong), QColor(120, 255, 155, soft), QColor(255, 255, 230, coreAlpha), QColor(145, 255, 175, strong), 8, 65.0};
    case EffectItem::Type::CastAssassin:
        return {QColor(185, 85, 255, strong), QColor(75, 35, 125, soft), QColor(245, 225, 255, coreAlpha), QColor(255, 90, 210, strong), 9, 180.0};
    default:
        return {QColor(255, 220, 90, strong), QColor(80, 190, 255, soft), QColor(255, 255, 230, coreAlpha), QColor(255, 245, 170, strong), 8, 80.0};
    }
}

} // namespace
//构造函数
EffectItem::EffectItem(Type type, const QPointF& start, const QPointF& end, QGraphicsItem* parent)
    : QGraphicsObject(parent), m_type(type), m_start(start), m_end(end)
{
    if (m_type == Type::HealBurst) m_life = 28;
    if (isCastEffect(m_type)) m_life = 24;
    setPos(0, 0);
    setZValue(3.0);
}

QRectF EffectItem::boundingRect() const {
    QRectF r(m_start, m_end);
    return r.normalized().adjusted(-70, -70, 70, 70);
}

bool EffectItem::advanceFrame() {
    ++m_age;
    update();
    return m_age < m_life;
}

//绘制
void EffectItem::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) {
    painter->setRenderHint(QPainter::Antialiasing);

    const qreal t = qBound(0.0, static_cast<qreal>(m_age) / qMax(1, m_life), 1.0);
    const qreal fade = 1.0 - t;

    if (isCastEffect(m_type)) {
        const QPointF center = m_end;
        const qreal pulse = qSin(t * M_PI);
        const qreal outerRadius = 18.0 + t * 42.0;
        const qreal innerRadius = 8.0 + pulse * 14.0;
        const CastPalette palette = castPalette(m_type, fade, pulse);

        painter->setPen(QPen(palette.outer, 3.2));
        painter->setBrush(QColor(palette.glow.red(), palette.glow.green(), palette.glow.blue(), static_cast<int>(55 * fade)));
        painter->drawEllipse(center, outerRadius, outerRadius * 0.62);

        painter->setPen(QPen(palette.accent, 2.0));
        painter->setBrush(Qt::NoBrush);
        painter->drawEllipse(center, innerRadius, innerRadius);

        painter->setPen(QPen(palette.accent, 2.2, Qt::SolidLine, Qt::RoundCap));
        for (int i = 0; i < palette.rays; ++i) {
            const qreal a = qDegreesToRadians((360.0 / palette.rays) * i + t * palette.spin);
            const QPointF ray(qCos(a), qSin(a));
            painter->drawLine(center + ray * (10.0 + t * 8.0), center + ray * (22.0 + t * 22.0));
        }

        if (m_type == Type::CastWarrior || m_type == Type::CastAssassin) {
            painter->setPen(QPen(palette.outer, 2.4, Qt::SolidLine, Qt::RoundCap));
            painter->drawArc(QRectF(center.x() - outerRadius * 0.8, center.y() - outerRadius * 0.48,
                                    outerRadius * 1.6, outerRadius * 0.96), 30 * 16, 235 * 16);
        } else if (m_type == Type::CastKnight) {
            QPolygonF shield;
            shield << center + QPointF(0, -innerRadius - 8)
                   << center + QPointF(innerRadius + 10, -2)
                   << center + QPointF(innerRadius * 0.55, innerRadius + 10)
                   << center + QPointF(-innerRadius * 0.55, innerRadius + 10)
                   << center + QPointF(-innerRadius - 10, -2);
            painter->setPen(QPen(palette.accent, 1.8));
            painter->drawPolygon(shield);
        } else if (m_type == Type::CastRanger) {
            painter->setPen(QPen(palette.outer, 2.0, Qt::SolidLine, Qt::RoundCap));
            painter->drawLine(center + QPointF(-outerRadius * 0.5, 0), center + QPointF(outerRadius * 0.5, 0));
            painter->drawLine(center + QPointF(outerRadius * 0.28, -8), center + QPointF(outerRadius * 0.5, 0));
            painter->drawLine(center + QPointF(outerRadius * 0.28, 8), center + QPointF(outerRadius * 0.5, 0));
        }

        painter->setPen(Qt::NoPen);
        painter->setBrush(palette.core);
        painter->drawEllipse(center, 7.0 + pulse * 5.0, 7.0 + pulse * 5.0);
        return;
    }

    if (m_type == Type::HealBurst) {
        const qreal radius = 10.0 + t * 34.0;
        QColor ring(255, 230, 120, static_cast<int>(190 * fade));
        QColor glow(120, 255, 150, static_cast<int>(85 * fade));
        painter->setPen(QPen(ring, 3));
        painter->setBrush(glow);
        painter->drawEllipse(m_end, radius, radius * 0.62);
        painter->setPen(QPen(QColor(255, 255, 220, static_cast<int>(210 * fade)), 2));
        painter->drawLine(m_end + QPointF(-8, -radius * 0.25), m_end + QPointF(8, -radius * 0.25));
        painter->drawLine(m_end + QPointF(0, -radius * 0.55), m_end + QPointF(0, radius * 0.05));
        return;
    }

    const QPointF delta = m_end - m_start;
    const QPointF cur = m_start + delta * t;
    const qreal len = qSqrt(delta.x() * delta.x() + delta.y() * delta.y());
    const QPointF dir = (len > 0.1) ? delta / len : QPointF(1, 0);
    const QPointF normal(-dir.y(), dir.x());
    const QPointF tail = cur - dir * 34.0;

    QColor main;
    QColor core;
    if (m_type == Type::Arrow) {
        main = QColor(110, 255, 155, static_cast<int>(230 * fade));
        core = QColor(230, 255, 220, static_cast<int>(255 * fade));
        painter->setPen(QPen(QColor(20, 50, 30, static_cast<int>(180 * fade)), 5, Qt::SolidLine, Qt::RoundCap));
        painter->drawLine(tail, cur);
        painter->setPen(QPen(main, 3, Qt::SolidLine, Qt::RoundCap));
        painter->drawLine(tail, cur);
        QPolygonF head;
        head << (cur + dir * 9.0)
             << (cur - dir * 8.0 + normal * 5.0)
             << (cur - dir * 5.0)
             << (cur - dir * 8.0 - normal * 5.0);
        painter->setPen(Qt::NoPen);
        painter->setBrush(core);
        painter->drawPolygon(head);
        return;
    }

    if (m_type == Type::Frost) {
        main = QColor(90, 190, 255, static_cast<int>(210 * fade));
        core = QColor(230, 250, 255, static_cast<int>(245 * fade));
    } else {
        main = QColor(255, 220, 110, static_cast<int>(210 * fade));
        core = QColor(255, 255, 220, static_cast<int>(245 * fade));
    }

    painter->setPen(QPen(main, 4, Qt::SolidLine, Qt::RoundCap));
    painter->drawLine(tail, cur);
    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(main.red(), main.green(), main.blue(), static_cast<int>(80 * fade)));
    painter->drawEllipse(cur, 13, 13);
    painter->setBrush(core);
    painter->drawEllipse(cur, 6, 6);

    if (t > 0.72) {
        const qreal burst = (t - 0.72) / 0.28;
        QColor burstColor = main;
        burstColor.setAlpha(static_cast<int>(180 * (1.0 - burst)));
        painter->setPen(QPen(burstColor, 2));
        for (int i = 0; i < 6; ++i) {
            const qreal a = qDegreesToRadians(60.0 * i);
            QPointF ray(qCos(a), qSin(a));
            painter->drawLine(m_end + ray * 6.0, m_end + ray * (10.0 + burst * 18.0));
        }
    }
}
