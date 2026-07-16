/*UnitItem 是棋盘上的单位可视化图元，负责：

绘制单位立绘或备用图形
显示血条和蓝条
显示装备图标
播放待机/移动/攻击/施法/死亡动画
处理鼠标拖拽
处理装备拖放
发出点击、悬停、拖拽等信号*/
#pragma once
#include <QGraphicsObject>
#include <QPoint>
#include <QPointF>
#include <QColor>
#include <QPixmap>
#include <QString>
#include <QVector>
#include <array>

class Unit;

class UnitItem : public QGraphicsObject {
    Q_OBJECT
public:
    //构造函数
    explicit UnitItem(Unit* unit, QGraphicsItem* parent = nullptr);

    QRectF boundingRect() const override;
    //绘制
    void   paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) override;
    //处理 hover、拖放等场景事件
    bool   sceneEvent(QEvent* event) override;

    //单位信息访问
    Unit*  unit()    const { return m_unit; }
    int    unitId()  const;
    QPoint gridPos() const { return m_gridPos; }
    void   setGridPos(const QPoint& p) { m_gridPos = p; }
    //位置和朝向
    void   snapToScenePos(const QPointF& pos);//立即移动到某个场景位置
    void   setTargetScenePos(const QPointF& pos);//设置目标位置，动画里可平滑移动过去
    void   setFacingLeft(bool left);//控制单位是否水平翻转
    //动画控制
    void   resetVisualState();//重置血量记录、浮动文字、动画帧
    void   advanceAnimation(bool smoothMovement);//每帧推进动画、移动和浮动文字

signals://信号，把 GUI 交互通知给 Game 或其他上层逻辑
    void dragStarted(int unitId, const QPoint& src, const QPointF& scenePos);
    void dragMoved  (int unitId, const QPoint& src, const QPointF& scenePos);
    void dragDropped(int unitId, const QPoint& src, const QPointF& scenePos);
    void unitClicked(int unitId);
    void unitHovered(int unitId);
    void unitHoverLeft(int unitId);
    void equipDropped(int unitId, int equipPoolSlot);

protected:
    //鼠标事件，处理单位拖拽和点击
    void mousePressEvent  (QGraphicsSceneMouseEvent* e) override;
    void mouseMoveEvent   (QGraphicsSceneMouseEvent* e) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent* e) override;

private:
    //枚举，作用：单位动画类型：待机、移动、攻击、施法、死亡
    enum class AnimKind { Idle = 0, Move, Attack, Cast, Dead, Count };
    //作用：战斗中飘字
    struct FloatingText {
        QString text;
        QColor color;
        QPointF offset;
        int life{0};
        int maxLife{90};
    };

    //资源加载函数
    void    ensureSpriteLoaded() const;
    QVector<QPixmap> loadFrames(AnimKind kind) const;
    QStringList animationFolders(AnimKind kind) const;
    QString spriteBasePathForUnit() const;
    QString fallbackSpriteRelativePathForUnit() const;
    //绘制辅助函数
    QString statTooltip() const;
    QColor  traitColor() const;
    AnimKind currentAnimKind() const;
    const QPixmap* currentSprite() const;
    qreal facingScale() const;
    void addFloatingText(const QString& text, const QColor& color, int stackIndex);

    Unit*  m_unit;
    QPoint m_gridPos;
    bool     m_dragging{false};
    QPointF  m_pressScenePos;
    QPointF  m_targetScenePos;
    mutable std::array<QVector<QPixmap>, static_cast<int>(AnimKind::Count)> m_frames;
    mutable std::array<bool, static_cast<int>(AnimKind::Count)> m_framesTried{};
    mutable QPixmap m_sprite;
    mutable bool    m_spriteTried{false};
    AnimKind m_currentAnim{AnimKind::Idle};
    int      m_frameIndex{0};
    int      m_animTick{0};
    int      m_lastHp{-1};
    int      m_lastMana{-1};
    QVector<FloatingText> m_floatTexts;
    int      m_floatSpawnIndex{0};
    int      m_hitFlashTicks{0};
    bool     m_facingLeft{false};
};
