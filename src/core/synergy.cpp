#include "core/synergy.h"
#include <QtGlobal>

QString Synergy::traitName(Trait t) {
    switch (t) {
    case Trait::Warrior:  return QString::fromUtf8("战士");
    case Trait::Mage:     return QString::fromUtf8("法师");
    case Trait::Ranger:   return QString::fromUtf8("游侠");
    case Trait::Knight:   return QString::fromUtf8("骑士");
    case Trait::Healer:   return QString::fromUtf8("祭司");
    case Trait::Assassin: return QString::fromUtf8("刺客");
    }
    return QString();
}

QMap<Trait, int> Synergy::countTraits(const QVector<Unit*>& boardUnits) {
    QMap<Trait, int> counts;
    for (Unit* u : boardUnits) {
        if (!u) continue;
        for (Trait t : u->traits())
            counts[t]++;
    }
    return counts;
}

void Synergy::applyBuffs(QVector<Unit*>& all) {
    // Separate player units on board
    QVector<Unit*> playerUnits;
    for (Unit* u : all)
        if (u && u->owner() == Owner::PlayerCtrl)
            playerUnits.append(u);

    QMap<Trait, int> counts = countTraits(playerUnits);

    for (Unit* u : all) {
        if (!u) continue;
        bool isPlayer = (u->owner() == Owner::PlayerCtrl);

        // ── Warrior: 2→HP+100 aura; 4→HP+250 ──────────────────────────
        if (u->hasTrait(Trait::Warrior) && isPlayer) {
            int n = counts.value(Trait::Warrior, 0);
            if (n >= 4)      u->applyFlatHpBonus(250);
            else if (n >= 2) u->applyFlatHpBonus(100);
        }

        // ── Mage: 3 → skill damage x2 ─────────────────────────────────
        if (u->hasTrait(Trait::Mage) && isPlayer) {
            if (counts.value(Trait::Mage, 0) >= 3)
                u->setSkillDmgMult(2.0f);
        }

        // ── Ranger: 2 → 30% chance to attack twice ─────────────────────
        if (u->hasTrait(Trait::Ranger) && isPlayer) {
            if (counts.value(Trait::Ranger, 0) >= 2)
                u->setDoubleAttackChance(0.30f);
        }

        // ── Knight: 2→15% dmg reduction aura; 4→30% ───────────────────
        // Implemented via shield top-up every frame in combat would be complex;
        // instead we pre-add a passive shield proportional to maxHp here.
        if (isPlayer) {
            int kn = counts.value(Trait::Knight, 0);
            if (kn >= 4) u->addShield(static_cast<int>(u->maxHp() * 0.30f));
            else if (kn >= 2) u->addShield(static_cast<int>(u->maxHp() * 0.15f));
        }

        // ── Healer: 2 → regen 20 HP every 3 seconds ───────────────────
        if (isPlayer && counts.value(Trait::Healer, 0) >= 2)
            u->setRegen(20);

        // ── Assassin: 2 → 25% crit chance ─────────────────────────────
        if (u->hasTrait(Trait::Assassin) && isPlayer) {
            if (counts.value(Trait::Assassin, 0) >= 2)
                u->setCritChance(0.25f);
        }
    }
}

QVector<SynergyEffect> Synergy::allEffects() {
    return {
        {Trait::Warrior,  2, QString::fromUtf8("战士 2"),  QString::fromUtf8("战士生命值 +100")},
        {Trait::Warrior,  4, QString::fromUtf8("战士 4"),  QString::fromUtf8("战士生命值 +250")},
        {Trait::Mage,     3, QString::fromUtf8("法师 3"),  QString::fromUtf8("法师技能伤害 ×2")},
        {Trait::Ranger,   2, QString::fromUtf8("游侠 2"),  QString::fromUtf8("游侠有 30% 概率连击")},
        {Trait::Knight,   2, QString::fromUtf8("骑士 2"),  QString::fromUtf8("全体获得 15% 护盾")},
        {Trait::Knight,   4, QString::fromUtf8("骑士 4"),  QString::fromUtf8("全体获得 30% 护盾")},
        {Trait::Healer,   2, QString::fromUtf8("祭司 2"),  QString::fromUtf8("全体每 3 秒回血 20")},
        {Trait::Assassin, 2, QString::fromUtf8("刺客 2"),  QString::fromUtf8("刺客 25% 暴击（双倍伤害）")},
    };
}
