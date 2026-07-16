#pragma once
#include <QString>
#include <QStringList>
#include "entity/unit.h"

class UnitFactory {
public:
    //创建单位
    static Unit* create(const QString& typeName);

    //获取所有单位类型
    static QStringList allTypes();

    //从 JSON 恢复单位
    static Unit* fromJson(const QJsonObject& obj);
};
