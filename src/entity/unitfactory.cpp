#include "entity/unitfactory.h"
#include "entity/fighter.h"
#include "entity/mage.h"
#include "entity/archer.h"
#include "entity/knight.h"
#include "entity/priest.h"
#include "entity/assassin.h"
#include "core/equipment.h"
#include <QJsonObject>

static Camp campFromString(const QString& s) {
    if (s == "Arcane") return Camp::Arcane;
    if (s == "Wild")   return Camp::Wild;
    if (s == "Holy")   return Camp::Holy;
    if (s == "Shadow") return Camp::Shadow;
    return Camp::Empire;
}

Unit* UnitFactory::create(const QString& typeName) {
    if (typeName == "Fighter")  return new Fighter();
    if (typeName == "Mage")     return new Mage();
    if (typeName == "Archer")   return new Archer();
    if (typeName == "Knight")   return new Knight();
    if (typeName == "Priest")   return new Priest();
    if (typeName == "Assassin") return new Assassin();
    return nullptr;
}

QStringList UnitFactory::allTypes() {
    return {"Fighter", "Mage", "Archer", "Knight", "Priest", "Assassin"};
}

static EquipType equipTypeFromString(const QString& s) {
    if (s == "IronSword")    return EquipType::IronSword;
    if (s == "ChainMail")    return EquipType::ChainMail;
    if (s == "SpeedGloves")  return EquipType::SpeedGloves;
    if (s == "BlueCrystal")  return EquipType::BlueCrystal;
    if (s == "SoulArmor")    return EquipType::SoulArmor;
    if (s == "BloodBlade")   return EquipType::BloodBlade;
    if (s == "FrostCrystal") return EquipType::FrostCrystal;
    return EquipType::None;
}

Unit* UnitFactory::fromJson(const QJsonObject& obj) {
    QString type = obj["type"].toString();
    Unit* u = create(type);
    if (!u) return nullptr;

    int star = obj["star"].toInt(1);
    u->setStarLevel(star);

    QString ownerStr = obj["owner"].toString("Player");
    u->setOwner(ownerStr == "Enemy" ? Owner::EnemyCtrl : Owner::PlayerCtrl);

    if (obj.contains("camp"))
        u->setCamp(campFromString(obj["camp"].toString()));

    int posX = obj["posX"].toInt(-1);
    int posY = obj["posY"].toInt(-1);
    u->setPos(QPoint(posX, posY));

    EquipType e0 = equipTypeFromString(obj["equip0"].toString("None"));
    EquipType e1 = equipTypeFromString(obj["equip1"].toString("None"));
    if (e0 != EquipType::None) u->applyEquip(Equipment{e0});
    if (e1 != EquipType::None) u->applyEquip(Equipment{e1});

    int hp   = obj["hp"].toInt(u->maxHp());
    int mana = obj["mana"].toInt(0);
    u->setHp(hp);
    u->setMana(mana);

    int state = obj["state"].toInt(static_cast<int>(u->hp() > 0 ? UnitState::Idle : UnitState::Dead));
    if (state < static_cast<int>(UnitState::Idle) || state > static_cast<int>(UnitState::Dead))
        state = static_cast<int>(UnitState::Idle);
    u->setState(static_cast<UnitState>(state));

    return u;
}
