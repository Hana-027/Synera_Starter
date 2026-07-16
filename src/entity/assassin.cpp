#include "entity/assassin.h"
#include "core/board.h"
#include <QtMath>

Assassin::Assassin()
    : Unit("Assassin", QString::fromUtf8("刺客"),
           300, 50, 1, 70, 50)
{
    m_camp = Camp::Shadow;
    m_traits.append(Trait::Assassin);
}

void Assassin::castSkill(QVector<Unit*>& all, Board& board) {
    // Shadow Strike: teleport next to farthest enemy, deal 3x ATK * skillDmgMult
    Unit* farthest = nullptr;
    double maxDist = -1.0;
    for (Unit* u : all) {
        if (!u || !u->isAlive() || u->owner() == m_owner) continue;
        double dx = u->position().x() - m_pos.x();
        double dy = u->position().y() - m_pos.y();
        double d  = qSqrt(dx*dx + dy*dy);
        if (d > maxDist) { maxDist = d; farthest = u; }
    }
    if (!farthest) return;

    // Find an empty cell adjacent to farthest enemy
    const int dx[] = {0,0,1,-1,1,1,-1,-1};
    const int dy[] = {1,-1,0,0,1,-1,1,-1};
    QPoint newPos(-1,-1);
    for (int d = 0; d < 8; ++d) {
        QPoint nb(farthest->position().x()+dx[d], farthest->position().y()+dy[d]);
        if (nb.x() < 0 || nb.x() >= BOARD_COLS) continue;
        if (nb.y() < 0 || nb.y() >= BOARD_ROWS) continue;
        if (!board.hasUnitAt(nb)) { newPos = nb; break; }
    }

    // Teleport
    if (newPos != QPoint(-1,-1)) {
        board.removeUnit(this);
        m_pos = newPos;
        board.addUnit(this, m_pos);
    }

    // Deal 3x ATK damage
    int dmg = static_cast<int>(m_atk * 3.0f * m_skillDmgMult);
    farthest->takeDamage(dmg);
    m_target = farthest;
    m_path.clear();
}

QString Assassin::skillName()        const { return QString::fromUtf8("暗影打击"); }
QString Assassin::skillDescription() const { return QString::fromUtf8("瞬移至最远敌人身旁，造成 3 倍攻击力伤害"); }
Unit*   Assassin::clone()            const { return new Assassin(*this); }
