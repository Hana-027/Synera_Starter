#pragma once
#include <QString>
#include <QJsonObject>

class Game;

class SaveLoad {
public:
    //把当前游戏状态保存到 JSON 文件
    static bool save(const Game& game, const QString& filePath);
    //从 JSON 文件恢复游戏状态
    static bool load(Game& game, const QString& filePath);
};
