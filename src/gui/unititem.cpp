#include "gui/unititem.h"
#include "entity/unit.h"
#include "core/synergy.h"
#include <QEvent>
#include <QCoreApplication>
#include <QGraphicsSceneMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QLineF>
#include <QFileInfo>
#include <QDir>
#include <QGraphicsSceneDragDropEvent>
#include <QMimeData>
#include <QtMath>

static QString equipmentRelativePath(EquipType type) {
    switch (type) {
    case EquipType::IronSword:    return "assets/equipment/IronSword.png";
    case EquipType::ChainMail:    return "assets/equipment/ChainMail.png";
    case EquipType::SpeedGloves:  return "assets/equipment/SpeedGloves.png";
    case EquipType::BlueCrystal:  return "assets/equipment/BlueCrystal.png";
    case EquipType::SoulArmor:    return "assets/equipment/SoulArmor.png";
    case EquipType::BloodBlade:   return "assets/equipment/BloodBlade.png";
    case EquipType::FrostCrystal: return "assets/equipment/FrostCrystal.png";
    default:                      return {};
    }
}

static QPixmap equipmentPixmap(EquipType type) {
    const QString relative = equipmentRelativePath(type);
    if (relative.isEmpty()) return {};
    const QString appDir = QCoreApplication::applicationDirPath();
    const QString roots[] = {
        QFileInfo(appDir + "/..").canonicalFilePath(),
        QFileInfo(appDir + "/../..").canonicalFilePath(),
        QFileInfo(appDir + "/../../..").canonicalFilePath(),
        appDir
    };
    for (const QString& root : roots) {
        if (root.isEmpty()) continue;
        QPixmap pix(root + "/" + relative);
        if (!pix.isNull()) return pix;
    }
    return {};
}

UnitItem::UnitItem(Unit* unit, QGraphicsItem* parent)
    : QGraphicsObject(parent), m_unit(unit)
{
    setAcceptedMouseButtons(Qt::LeftButton);
    setAcceptHoverEvents(true);
    setAcceptDrops(true);
    m_targetScenePos = pos();
    if (m_unit) {
        m_lastHp = m_unit->hp();
        m_lastMana = m_unit->mana();
    }
}

bool UnitItem::sceneEvent(QEvent* event) {
    if (event->type() == QEvent::GraphicsSceneHoverEnter) {
        emit unitHovered(unitId());
        return QGraphicsObject::sceneEvent(event);
    }
    if (event->type() == QEvent::GraphicsSceneHoverLeave) {
        emit unitHoverLeft(unitId());
        return QGraphicsObject::sceneEvent(event);
    }
    if (event->type() == QEvent::GraphicsSceneDragEnter || event->type() == QEvent::GraphicsSceneDragMove) {
        auto* de = static_cast<QGraphicsSceneDragDropEvent*>(event);
        if (de->mimeData()->hasFormat("application/x-synera-equip")) {
            de->acceptProposedAction();
            return true;
        }
    }
    if (event->type() == QEvent::GraphicsSceneDrop) {
        auto* de = static_cast<QGraphicsSceneDragDropEvent*>(event);
        if (de->mimeData()->hasFormat("application/x-synera-equip")) {
            bool ok = false;
            const int slot = QString::fromUtf8(de->mimeData()->data("application/x-synera-equip")).toInt(&ok);
            if (ok) emit equipDropped(unitId(), slot);
            de->acceptProposedAction();
            return true;
        }
    }
    return QGraphicsObject::sceneEvent(event);
}

QRectF UnitItem::boundingRect() const { return QRectF(-54, -80, 108, 138); }

void UnitItem::snapToScenePos(const QPointF& scenePos) {
    m_targetScenePos = scenePos;
    setPos(scenePos);
}

void UnitItem::setTargetScenePos(const QPointF& scenePos) {
    if (m_targetScenePos.isNull() && pos().isNull())
        setPos(scenePos);
    m_targetScenePos = scenePos;
}

void UnitItem::setFacingLeft(bool left) {
    if (m_facingLeft == left) return;
    m_facingLeft = left;
    update();
}

void UnitItem::resetVisualState() {
    if (m_unit) {
        m_lastHp = m_unit->hp();
        m_lastMana = m_unit->mana();
    }
    m_floatTexts.clear();
    m_floatSpawnIndex = 0;
    m_hitFlashTicks = 0;
    m_currentAnim = AnimKind::Idle;
    m_frameIndex = 0;
    m_animTick = 0;
    update();
}

void UnitItem::addFloatingText(const QString& text, const QColor& color, int stackIndex) {
    FloatingText fx;
    fx.text = text;
    fx.color = color;
    fx.life = 90;
    fx.maxLife = 90;
    const qreal side = (stackIndex % 2 == 0) ? -1.0 : 1.0;
    fx.offset = QPointF(side * (14.0 + (stackIndex % 3) * 8.0), -25.0 - (stackIndex % 4) * 5.0);
    m_floatTexts.append(fx);
    while (m_floatTexts.size() > 8)
        m_floatTexts.removeFirst();
}

void UnitItem::advanceAnimation(bool smoothMovement) {
    if (!m_unit) return;

    const AnimKind nextAnim = currentAnimKind();
    if (nextAnim != m_currentAnim) {
        m_currentAnim = nextAnim;
        m_frameIndex = 0;
        m_animTick = 0;
    }

    ensureSpriteLoaded();

    if (++m_animTick >= 2) {
        m_animTick = 0;
        const QVector<QPixmap>& frames = m_frames[static_cast<int>(m_currentAnim)];
        if (!frames.isEmpty()) {
            if (m_currentAnim == AnimKind::Dead)
                m_frameIndex = qMin(m_frameIndex + 1, frames.size() - 1);
            else
                m_frameIndex = (m_frameIndex + 1) % frames.size();
        }
    }

    if (m_lastHp >= 0 && m_unit->hp() != m_lastHp) {
        const int delta = m_unit->hp() - m_lastHp;
        if (delta < 0) {
            m_hitFlashTicks = 5;
            addFloatingText(QString::number(delta), QColor(255, 72, 72), m_floatSpawnIndex++);
        } else {
            addFloatingText(QString("+%1").arg(delta), QColor(80, 235, 105), m_floatSpawnIndex++);
        }
    }
    m_lastHp = m_unit->hp();

    if (m_lastMana >= 0 && m_unit->mana() != m_lastMana) {
        const int delta = m_unit->mana() - m_lastMana;
        if (delta < 0)
            addFloatingText(QString::number(delta), QColor(150, 135, 255), m_floatSpawnIndex++);
    }
    m_lastMana = m_unit->mana();

    for (int i = m_floatTexts.size() - 1; i >= 0; --i) {
        --m_floatTexts[i].life;
        if (m_floatTexts[i].life <= 0)
            m_floatTexts.removeAt(i);
    }
    if (m_hitFlashTicks > 0) --m_hitFlashTicks;

    if (smoothMovement && !m_dragging) {
        const QPointF delta = m_targetScenePos - pos();
        if (QLineF(QPointF(0, 0), delta).length() > 1.0)
            setPos(pos() + delta * 0.35);
        else
            setPos(m_targetScenePos);
    } else if (!m_dragging) {
        setPos(m_targetScenePos);
    }

    update();
}

QColor UnitItem::traitColor() const {
    if (!m_unit || m_unit->traits().isEmpty()) return QColor(100,150,200);
    switch (m_unit->traits().first()) {
    case Trait::Warrior:  return QColor(210, 80, 80);
    case Trait::Mage:     return QColor(100,100,220);
    case Trait::Ranger:   return QColor(80, 180, 80);
    case Trait::Knight:   return QColor(200,160, 50);
    case Trait::Healer:   return QColor(200,100,200);
    case Trait::Assassin: return QColor(80, 80, 80);
    }
    return QColor(120,120,120);
}

void UnitItem::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) {
    painter->setRenderHint(QPainter::Antialiasing);
    if (!m_unit) return;

    ensureSpriteLoaded();

    const qreal starScale = (m_unit->starLevel() >= 3) ? 1.30
                         : (m_unit->starLevel() == 2) ? 1.15
                         : 1.00;

    QColor aura;
    if (m_unit->starLevel() >= 2)
        aura = QColor(255, 205, 45, 210);
    else
        aura = m_unit->owner() == Owner::PlayerCtrl ? QColor(90, 190, 255, 80) : QColor(255, 90, 90, 80);
    painter->setPen(QPen(aura, 2));
    painter->setBrush(QColor(aura.red(), aura.green(), aura.blue(), m_unit->starLevel() >= 2 ? 85 : 26));
    painter->drawEllipse(QRectF(-34 * starScale, -34 * starScale, 68 * starScale, 68 * starScale));

    painter->setPen(Qt::NoPen);
    if (m_unit->starLevel() >= 2)
        painter->setBrush(QColor(255, 185, 30, 185));
    else
        painter->setBrush(QColor(0, 0, 0, 90));
    painter->drawEllipse(QRectF(-27 * starScale, 17, 54 * starScale, 17));

    // ── Body ──────────────────────────────────────────────────────────────
    const QPixmap* sprite = currentSprite();
    if (sprite && !sprite->isNull()) {
        const qreal direction = facingScale();
        const QVector<QPixmap>& frames = m_frames[static_cast<int>(m_currentAnim)];
        const qreal progress = frames.isEmpty() ? 0.0 : (qreal)m_frameIndex / qMax(1, frames.size() - 1);
        const bool striking = (m_currentAnim == AnimKind::Attack || m_currentAnim == AnimKind::Cast);
        const qreal lunge = striking ? qSin(progress * M_PI) * 6.0 : 0.0;
        const qreal shake = (m_hitFlashTicks > 0) ? ((m_hitFlashTicks % 2 == 0) ? -3.0 : 3.0) : 0.0;

        painter->save();
        painter->translate(shake + direction * lunge, 0);
        painter->translate(0, -3);
        painter->scale(direction, 1.0);
        painter->drawPixmap(QRectF(-39 * starScale, -42 * starScale, 78 * starScale, 78 * starScale), *sprite, sprite->rect());
        painter->restore();

        if (m_hitFlashTicks > 0) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(QColor(255, 70, 70, 70));
            painter->drawEllipse(QRectF(-34 * starScale, -36 * starScale, 68 * starScale, 70 * starScale));
        }
    } else {
        QColor col = traitColor();
        // Shadow
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(0,0,0,80));
        painter->drawEllipse(QRectF(-16,10,32,10));
        // Body hex badge
        QPolygonF badge;
        badge << QPointF(0,-22) << QPointF(19,-11) << QPointF(19,11)
              << QPointF(0,22)  << QPointF(-19,11) << QPointF(-19,-11);
        painter->setPen(QPen(col.darker(180), 2));
        painter->setBrush(m_hitFlashTicks > 0 ? QColor(255,120,120) : col);
        painter->drawPolygon(badge);
        // Name initial
        painter->setPen(Qt::white);
        QFont f = painter->font(); f.setPointSize(10); f.setBold(true);
        painter->setFont(f);
        painter->drawText(QRectF(-19,-19,38,38), Qt::AlignCenter,
                          m_unit->displayName().left(1));
    }

    // ── Star indicator ─────────────────────────────────────────────────
    {
        const int filledStars = qBound(1, m_unit->starLevel(), 2);
        for (int i = 0; i < 2; ++i) {
            const QPointF c(7 + i * 13, -42);
            QPolygonF star;
            for (int p = 0; p < 10; ++p) {
                const qreal r = (p % 2 == 0) ? 5.4 : 2.5;
                const qreal a = qDegreesToRadians(-90.0 + p * 36.0);
                star << QPointF(c.x() + r * qCos(a), c.y() + r * qSin(a));
            }
            if (i < filledStars) {
                painter->setPen(QPen(QColor(110, 74, 14), 1));
                painter->setBrush(QColor(255, 215, 78));
                painter->drawPolygon(star);
            } else {
                painter->setPen(QPen(QColor(105, 92, 54), 1));
                painter->setBrush(QColor(18, 17, 16, 210));
                painter->drawPolygon(star);
            }
        }
    }

    // ── HP / Mana bars ───────────────────────────────────────────────────────
    const qreal barW = 76, hpH = 7, manaH = 6;
    const qreal barX = -38, hpY = 29, manaY = hpY + hpH + 3;
    painter->setPen(QPen(QColor(20,20,24), 1));
    painter->setBrush(QColor(45,45,50));
    painter->drawRoundedRect(QRectF(barX, hpY, barW, hpH), 2, 2);
    if (m_unit->maxHp() > 0) {
        const float ratio = qBound(0.0f, (float)m_unit->hp() / m_unit->maxHp(), 1.0f);
        QColor hpColor = (ratio > 0.5f) ? QColor(80,220,80)
                       : (ratio > 0.25f) ? QColor(220,200,50) : QColor(220,60,60);
        painter->setPen(Qt::NoPen);
        painter->setBrush(hpColor);
        painter->drawRoundedRect(QRectF(barX + 1, hpY + 1, (barW - 2) * ratio, hpH - 2), 2, 2);
    }
    painter->setPen(QPen(QColor(20,20,24), 1));
    painter->setBrush(QColor(25,30,70));
    painter->drawRoundedRect(QRectF(barX, manaY, barW, manaH), 2, 2);
    if (m_unit->maxMana() > 0) {
        const float ratio = qBound(0.0f, (float)m_unit->mana() / m_unit->maxMana(), 1.0f);
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(70,130,255));
        painter->drawRoundedRect(QRectF(barX + 1, manaY + 1, (barW - 2) * ratio, manaH - 2), 2, 2);
    }
    QFont barFont = painter->font();
    barFont.setPointSize(6);
    barFont.setBold(true);
    painter->setFont(barFont);
    painter->setPen(Qt::white);
    painter->drawText(QRectF(barX, hpY - 1, barW, hpH + 2), Qt::AlignCenter,
                      QString("HP %1/%2").arg(m_unit->hp()).arg(m_unit->maxHp()));
    painter->drawText(QRectF(barX, manaY - 1, barW, manaH + 2), Qt::AlignCenter,
                      QString("Mana %1/%2").arg(m_unit->mana()).arg(m_unit->maxMana()));

    // ── Equipment icons ───────────────────────────────────────────────────
    for (int i = 0; i < m_unit->equipSlots(); ++i) {
        const Equipment& eq = m_unit->equip(i);
        if (!eq.isValid()) continue;
        qreal ex = barX + i * 16;
        QRectF iconRect(ex, manaY + 8, 14, 14);
        QPixmap pix = equipmentPixmap(eq.type);
        if (!pix.isNull()) {
            painter->setPen(QPen(QColor(100,80,20), 1));
            painter->setBrush(QColor(25, 24, 22, 170));
            painter->drawRect(iconRect);
            painter->drawPixmap(iconRect.adjusted(1, 1, -1, -1), pix, pix.rect());
        } else {
            painter->setBrush(QColor(180,140,40));
            painter->setPen(QPen(QColor(100,80,20), 1));
            painter->drawRect(iconRect);
            painter->setPen(Qt::white);
            QFont sf = painter->font(); sf.setPointSize(7); painter->setFont(sf);
            painter->drawText(iconRect, Qt::AlignCenter, eq.name().left(1));
        }
    }

    // ── Owner indicator (border color) ────────────────────────────────────
    // ── Floating combat text ───────────────────────────────────────────────
    for (const FloatingText& fx : m_floatTexts) {
        const qreal age = 1.0 - static_cast<qreal>(fx.life) / qMax(1, fx.maxLife);
        const qreal rise = age * 38.0;
        const qreal alpha = (age < 0.55) ? 1.0 : qBound(0.0, 1.0 - (age - 0.55) / 0.45, 1.0);
        QColor fill = fx.color;
        fill.setAlphaF(alpha);
        QColor outline(18, 18, 24, static_cast<int>(210 * alpha));

        QFont fxFont = painter->font();
        fxFont.setPointSizeF(10.0 + (1.0 - age) * 1.8);
        fxFont.setBold(true);
        painter->setFont(fxFont);

        const QPointF center(fx.offset.x(), fx.offset.y() - rise);
        QPainterPath path;
        path.addText(center - QPointF(15, 0), fxFont, fx.text);
        painter->setPen(QPen(outline, 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter->setBrush(fill);
        painter->drawPath(path);
        painter->setPen(Qt::NoPen);
        painter->drawPath(path);
    }
}

void UnitItem::ensureSpriteLoaded() const {
    const int kindIndex = static_cast<int>(m_currentAnim);
    if (!m_framesTried[kindIndex]) {
        m_framesTried[kindIndex] = true;
        m_frames[kindIndex] = loadFrames(m_currentAnim);
    }

    if (m_spriteTried) return;
    m_spriteTried = true;

    const QString path = fallbackSpriteRelativePathForUnit();
    if (path.isEmpty()) return;

    const QString appDir = QCoreApplication::applicationDirPath();
    const QString roots[] = {
        QFileInfo(appDir + "/..").canonicalFilePath(),
        QFileInfo(appDir + "/../..").canonicalFilePath(),
        QFileInfo(appDir + "/../../..").canonicalFilePath(),
    };

    QPixmap pix;
    for (const QString& root : roots) {
        if (root.isEmpty()) continue;
        if (pix.load(root + "/" + path)) break;
    }
    if (!pix.isNull())
        m_sprite = pix.scaled(86, 86, Qt::KeepAspectRatio, Qt::SmoothTransformation);
}

QVector<QPixmap> UnitItem::loadFrames(AnimKind kind) const {
    QVector<QPixmap> frames;
    const QString basePath = spriteBasePathForUnit();
    if (basePath.isEmpty()) return frames;

    const QString appDir = QCoreApplication::applicationDirPath();
    const QString roots[] = {
        QFileInfo(appDir + "/..").canonicalFilePath(),
        QFileInfo(appDir + "/../..").canonicalFilePath(),
        QFileInfo(appDir + "/../../..").canonicalFilePath(),
        appDir
    };

    for (const QString& folder : animationFolders(kind)) {
        for (const QString& root : roots) {
            if (root.isEmpty()) continue;
            QDir dir(root + "/" + basePath + "/" + folder);
            if (!dir.exists()) continue;
            const QStringList files = dir.entryList(QStringList() << "*.png", QDir::Files, QDir::Name);
            for (const QString& file : files) {
                QPixmap pix(dir.absoluteFilePath(file));
                if (!pix.isNull())
                    frames.append(pix.scaled(86, 86, Qt::KeepAspectRatio, Qt::SmoothTransformation));
            }
            if (!frames.isEmpty()) return frames;
        }
    }
    return frames;
}

QStringList UnitItem::animationFolders(AnimKind kind) const {
    switch (kind) {
    case AnimKind::Idle:   return {"Idle", "Idle Blinking", "Idle Blink"};
    case AnimKind::Move:   return {"Running", "Walking", "Run Slashing", "Run Throwing", "Sliding", "Jump Loop"};
    case AnimKind::Attack: return {"Slashing in The Air", "Slashing", "Attacking", "Throwing", "Throwing in The Air"};
    case AnimKind::Cast:   return {"Throwing", "Throwing in The Air", "Taunt", "Slashing in The Air", "Slashing", "Attacking"};
    case AnimKind::Dead:   return {"Dying", "Falling Down", "Hurt"};
    case AnimKind::Count:  break;
    }
    return {"Idle"};
}

QString UnitItem::spriteBasePathForUnit() const {
    if (!m_unit) return {};
    const QString& type = m_unit->typeName();
    if (type == "Fighter")
        return "assets/craftpix-reaper-man-chibi-2d-game-sprites/Reaper_Man_1/PNG/PNG Sequences";
    if (type == "Mage")
        return "assets/craftpix-reaper-man-chibi-2d-game-sprites/Reaper_Man_2/PNG/PNG Sequences";
    if (type == "Archer")
        return "assets/craftpix-satyr-tiny-style-2d-sprites/PNG/Satyr_01/PNG Sequences";
    if (type == "Knight")
        return "assets/craftpix-satyr-tiny-style-2d-sprites/PNG/Satyr_03/PNG Sequences";
    if (type == "Priest")
        return "assets/craftpix-satyr-tiny-style-2d-sprites/PNG/Satyr_02/PNG Sequences";
    if (type == "Assassin")
        return "assets/craftpix-reaper-man-chibi-2d-game-sprites/Reaper_Man_3/PNG/PNG Sequences";
    return {};
}

QString UnitItem::fallbackSpriteRelativePathForUnit() const {
    if (!m_unit) return {};
    const QString& type = m_unit->typeName();
    if (type == "Fighter")
        return "assets/craftpix-reaper-man-chibi-2d-game-sprites/Reaper_Man_1/PNG/PNG Sequences/Slashing in The Air/0_Reaper_Man_Slashing in The Air_005.png";
    if (type == "Mage")
        return "assets/craftpix-reaper-man-chibi-2d-game-sprites/Reaper_Man_2/PNG/PNG Sequences/Idle/0_Reaper_Man_Idle_000.png";
    if (type == "Archer")
        return "assets/craftpix-satyr-tiny-style-2d-sprites/PNG/Satyr_01/PNG Sequences/Idle/Satyr_01_Idle_000.png";
    if (type == "Knight")
        return "assets/craftpix-satyr-tiny-style-2d-sprites/PNG/Satyr_03/PNG Sequences/Idle/Satyr_03_Idle_000.png";
    if (type == "Priest")
        return "assets/craftpix-satyr-tiny-style-2d-sprites/PNG/Satyr_02/PNG Sequences/Idle/Satyr_02_Idle_000.png";
    if (type == "Assassin")
        return "assets/craftpix-reaper-man-chibi-2d-game-sprites/Reaper_Man_3/PNG/PNG Sequences/Idle/0_Reaper_Man_Idle_000.png";
    return {};
}

UnitItem::AnimKind UnitItem::currentAnimKind() const {
    if (!m_unit || !m_unit->isAlive()) return AnimKind::Dead;
    switch (m_unit->state()) {
    case UnitState::Moving:    return AnimKind::Move;
    case UnitState::Attacking: return AnimKind::Attack;
    case UnitState::Casting:   return AnimKind::Cast;
    case UnitState::Dead:      return AnimKind::Dead;
    case UnitState::Idle:      return AnimKind::Idle;
    }
    return AnimKind::Idle;
}

const QPixmap* UnitItem::currentSprite() const {
    ensureSpriteLoaded();
    const QVector<QPixmap>& frames = m_frames[static_cast<int>(m_currentAnim)];
    if (!frames.isEmpty()) return &frames[qBound(0, m_frameIndex, frames.size() - 1)];
    return m_sprite.isNull() ? nullptr : &m_sprite;
}

qreal UnitItem::facingScale() const {
    return m_facingLeft ? -1.0 : 1.0;
}

int UnitItem::unitId() const { return m_unit ? m_unit->id() : -1; }

QString UnitItem::statTooltip() const {
    if (!m_unit) return {};
    QString owner = (m_unit->owner() == Owner::PlayerCtrl)
        ? QString::fromUtf8("己方") : QString::fromUtf8("敌方");
    QString traits;
    for (Trait t : m_unit->traits())
        traits += Synergy::traitName(t) + " ";
    QString equips;
    for (int i = 0; i < m_unit->equipSlots(); ++i) {
        const Equipment& eq = m_unit->equip(i);
        equips += eq.isValid() ? eq.name() : QString::fromUtf8("空");
        if (i + 1 < m_unit->equipSlots()) equips += " / ";
    }
    return QString::fromUtf8(
        "%1 ★%2 [%3]\nHP %4/%5  ATK %6  Range %7\nMana %8/%9\n羁绊：%10\n装备：%11\n技能：%12 - %13")
        .arg(m_unit->displayName())
        .arg(m_unit->starLevel())
        .arg(owner)
        .arg(m_unit->hp()).arg(m_unit->maxHp())
        .arg(m_unit->atk()).arg(m_unit->range())
        .arg(m_unit->mana()).arg(m_unit->maxMana())
        .arg(traits.trimmed())
        .arg(equips)
        .arg(m_unit->skillName())
        .arg(m_unit->skillDescription());
}

void UnitItem::mousePressEvent(QGraphicsSceneMouseEvent* e) {
    if (e->button() != Qt::LeftButton) { QGraphicsObject::mousePressEvent(e); return; }
    m_dragging = true;
    m_pressScenePos = e->scenePos();
    emit dragStarted(unitId(), m_gridPos, e->scenePos());
    e->accept();
}

void UnitItem::mouseMoveEvent(QGraphicsSceneMouseEvent* e) {
    if (!m_dragging) { QGraphicsObject::mouseMoveEvent(e); return; }
    setPos(e->scenePos()); // follow mouse
    emit dragMoved(unitId(), m_gridPos, e->scenePos());
    e->accept();
}

void UnitItem::mouseReleaseEvent(QGraphicsSceneMouseEvent* e) {
    if (!m_dragging || e->button() != Qt::LeftButton) {
        QGraphicsObject::mouseReleaseEvent(e); return;
    }
    const bool clickOnly = QLineF(m_pressScenePos, e->scenePos()).length() < 6.0;
    m_dragging = false;
    if (clickOnly)
        emit unitClicked(unitId());
    else
        emit dragDropped(unitId(), m_gridPos, e->scenePos());
    e->accept();
}
