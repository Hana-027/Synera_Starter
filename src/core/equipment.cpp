#include "core/equipment.h"

bool Equipment::isAdvanced() const {
    return type == EquipType::SoulArmor
        || type == EquipType::BloodBlade
        || type == EquipType::FrostCrystal;
}

QString Equipment::name() const {
    switch (type) {
    case EquipType::IronSword:    return QString::fromUtf8("铁剑");
    case EquipType::ChainMail:    return QString::fromUtf8("锁子甲");
    case EquipType::SpeedGloves:  return QString::fromUtf8("急速手套");
    case EquipType::BlueCrystal:  return QString::fromUtf8("蓝水晶");
    case EquipType::SoulArmor:    return QString::fromUtf8("魂甲");
    case EquipType::BloodBlade:   return QString::fromUtf8("血刃");
    case EquipType::FrostCrystal: return QString::fromUtf8("霜晶");
    default:                      return QString::fromUtf8("无");
    }
}

QString Equipment::description() const {
    switch (type) {
    case EquipType::IronSword:    return QString::fromUtf8("攻击力 +15");
    case EquipType::ChainMail:    return QString::fromUtf8("生命值 +150");
    case EquipType::SpeedGloves:  return QString::fromUtf8("攻击速度 +20%");
    case EquipType::BlueCrystal:  return QString::fromUtf8("最大法力值 -30");
    case EquipType::SoulArmor:    return QString::fromUtf8("攻击力 +10, 生命值 +100");
    case EquipType::BloodBlade:   return QString::fromUtf8("攻击力 +20, 吸血 20%");
    case EquipType::FrostCrystal: return QString::fromUtf8("法力 -20, 攻速 +10%");
    default:                      return QString();
    }
}

int Equipment::atkBonus() const {
    switch (type) {
    case EquipType::IronSword:    return 15;
    case EquipType::SoulArmor:    return 10;
    case EquipType::BloodBlade:   return 20;
    default:                      return 0;
    }
}

int Equipment::hpBonus() const {
    switch (type) {
    case EquipType::ChainMail:  return 150;
    case EquipType::SoulArmor:  return 100;
    default:                    return 0;
    }
}

int Equipment::maxManaReduction() const {
    switch (type) {
    case EquipType::BlueCrystal:  return 30;
    case EquipType::FrostCrystal: return 20;
    default:                      return 0;
    }
}

float Equipment::attackCdMult() const {
    switch (type) {
    case EquipType::SpeedGloves:  return 0.80f;
    case EquipType::FrostCrystal: return 0.90f;
    default:                      return 1.0f;
    }
}

bool Equipment::hasLifesteal() const {
    return type == EquipType::BloodBlade;
}

bool Equipment::canSynthesize(EquipType a, EquipType b, EquipType& out) {
    auto match = [&](EquipType x, EquipType y) {
        return (a == x && b == y) || (a == y && b == x);
    };
    if (match(EquipType::IronSword,   EquipType::ChainMail))   { out = EquipType::SoulArmor;    return true; }
    if (match(EquipType::IronSword,   EquipType::SpeedGloves)) { out = EquipType::BloodBlade;   return true; }
    if (match(EquipType::SpeedGloves, EquipType::BlueCrystal)) { out = EquipType::FrostCrystal; return true; }
    return false;
}
