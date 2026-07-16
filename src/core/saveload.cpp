#include "core/saveload.h"
#include "core/game.h"
#include "core/constants.h"
#include "gui/unititem.h"
#include "entity/unitfactory.h"
#include <QFile>
#include <QGraphicsScene>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

bool SaveLoad::save(const Game& game, const QString& filePath) {
    QJsonObject root;

    QJsonObject player;
    player["hp"]      = game.hp();
    player["gold"]    = game.gold();
    player["popCap"]  = game.popCap();
    player["round"]   = game.round();
    player["phase"]   = static_cast<int>(game.phase());
    player["wins"]    = game.playerWins();
    player["losses"]  = game.playerLosses();
    player["finished"] = game.gameFinished();
    root["player"]    = player;

    QJsonArray boardArr;
    QJsonArray enemyArr;
    for (Unit* u : game.m_board.allBoardUnits()) {
        if (!u) continue;
        if (u->owner() == Owner::PlayerCtrl)
            boardArr.append(u->toJson());
        else if (u->owner() == Owner::EnemyCtrl)
            enemyArr.append(u->toJson());
    }
    root["board"] = boardArr;
    root["enemies"] = enemyArr;

    QJsonArray benchArr;
    for (int i = 0; i < BENCH_SIZE; ++i) {
        Unit* u = game.m_board.getAtBench(i);
        if (!u) continue;
        QJsonObject obj = u->toJson();
        obj["benchSlot"] = i;
        benchArr.append(obj);
    }
    root["bench"] = benchArr;

    QJsonArray equipArr;
    for (const Equipment& eq : game.equipPool()) {
        equipArr.append(static_cast<int>(eq.type));
    }
    root["equipPool"] = equipArr;

    QJsonArray shopArr;
    for (Unit* u : game.shopUnits()) {
        if (u) shopArr.append(u->typeName());
        else   shopArr.append(QString(""));
    }
    root["shopSlots"] = shopArr;

    QJsonDocument doc(root);
    QFile f(filePath);
    if (!f.open(QIODevice::WriteOnly)) return false;
    f.write(doc.toJson());
    return true;
}

bool SaveLoad::load(Game& game, const QString& filePath) {
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly)) return false;

    QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    if (doc.isNull() || !doc.isObject()) return false;

    QJsonObject root = doc.object();
    if (!root.contains("player")) return false;

    game.m_combatTimer->stop();
    game.m_combat->reset();
    game.clearPendingEquip();
    game.m_pendingCombatResolve = false;
    game.m_pendingCombatPlayerWon = false;
    game.m_combatResolveDelayTicks = 0;

    game.m_board.clearAll();
    qDeleteAll(game.m_units);
    game.m_units.clear();
    for (UnitItem* ui : game.m_unitItems) {
        game.m_scene->removeItem(ui);
        delete ui;
    }
    game.m_unitItems.clear();
    game.m_unitItemById.clear();

    for (Unit* u : game.m_shop->offeredUnits())
        delete u;
    game.m_shop->m_slots.fill(nullptr, SHOP_SLOTS);
    game.m_shop->m_equipPool.clear();

    QJsonObject player = root["player"].toObject();
    game.m_shop->setGold(player["gold"].toInt(INIT_GOLD));
    game.m_shop->setHp(player["hp"].toInt(INIT_HP));
    game.m_shop->setPopCap(player["popCap"].toInt(INIT_POP_CAP));
    game.m_shop->setRound(player["round"].toInt(1));
    const int phaseValue = player["phase"].toInt(static_cast<int>(GamePhase::Prep));
    if (phaseValue >= static_cast<int>(GamePhase::Prep) && phaseValue <= static_cast<int>(GamePhase::Resolve))
        game.m_phase = static_cast<GamePhase>(phaseValue);
    else
        game.m_phase = GamePhase::Prep;
    game.m_playerWins = player["wins"].toInt(0);
    game.m_playerLosses = player["losses"].toInt(0);
    game.m_gameFinished = player["finished"].toBool(false);

    QVector<Unit*> restoredPlayerBoardUnits;
    QVector<Unit*> restoredEnemyUnits;

    for (const QJsonValue& v : root["board"].toArray()) {
        Unit* u = UnitFactory::fromJson(v.toObject());
        if (!u) continue;
        u->setOwner(Owner::PlayerCtrl);
        QPoint pos(v.toObject()["posX"].toInt(), v.toObject()["posY"].toInt());
        if (game.m_board.addUnit(u, pos)) {
            game.m_units.append(u);
            restoredPlayerBoardUnits.append(u);
            game.addUnitToScene(u);
        } else {
            delete u;
        }
    }

    for (const QJsonValue& v : root["bench"].toArray()) {
        Unit* u = UnitFactory::fromJson(v.toObject());
        if (!u) continue;
        u->setOwner(Owner::PlayerCtrl);
        int slot = v.toObject()["benchSlot"].toInt(-1);
        if (game.m_board.addToBench(u, slot)) {
            game.m_units.append(u);
            game.addUnitToScene(u);
        } else {
            delete u;
        }
    }

    for (const QJsonValue& v : root.value("enemies").toArray()) {
        Unit* u = UnitFactory::fromJson(v.toObject());
        if (!u) continue;
        u->setOwner(Owner::EnemyCtrl);
        QPoint pos(v.toObject()["posX"].toInt(), v.toObject()["posY"].toInt());
        if (game.m_board.addUnit(u, pos)) {
            restoredEnemyUnits.append(u);
            game.addUnitToScene(u);
        } else {
            delete u;
        }
    }

    for (const QJsonValue& v : root.value("equipPool").toArray()) {
        EquipType t = static_cast<EquipType>(v.toInt(0));
        if (t != EquipType::None)
            game.m_shop->m_equipPool.append(Equipment{t});
    }
    emit game.equipPoolChanged();

    const QJsonArray shopArr = root.value("shopSlots").toArray();
    for (int i = 0; i < SHOP_SLOTS; ++i) {
        delete game.m_shop->m_slots[i];
        game.m_shop->m_slots[i] = nullptr;
        if (i < shopArr.size()) {
            QString type = shopArr[i].toString();
            if (!type.isEmpty())
                game.m_shop->m_slots[i] = UnitFactory::create(type);
        }
    }
    emit game.shopRefreshed();

    if (game.m_phase == GamePhase::Combat) {
        game.m_combat->restore(restoredPlayerBoardUnits, restoredEnemyUnits, !game.m_gameFinished);
        if (!game.m_gameFinished && !restoredEnemyUnits.isEmpty())
            game.m_combatTimer->start(COMBAT_INTERVAL_MS);
    } else if (game.m_phase == GamePhase::Resolve) {
        game.m_combat->restore(restoredPlayerBoardUnits, restoredEnemyUnits, false);
    }

    game.syncFromBoard();
    emit game.phaseChanged(game.m_phase);
    emit game.scoreChanged(game.m_playerWins, game.m_playerLosses);
    emit game.boardChanged();
    emit game.synergyChanged();
    return true;
}
