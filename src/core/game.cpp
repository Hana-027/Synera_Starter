#include "core/game.h"
#include "core/saveload.h"
#include "core/networkmanager.h"
#include "core/constants.h"
#include "entity/unitfactory.h"
#include "gui/griditem.h"
#include "gui/unititem.h"
#include "gui/effectitem.h"
#include <QGraphicsScene>
#include <QGraphicsRectItem>
#include <QGraphicsEllipseItem>
#include <QGraphicsLineItem>
#include <QGraphicsTextItem>
#include <QGraphicsPixmapItem>
#include <QLinearGradient>
#include <QCoreApplication>
#include <QFileInfo>
#include <QPixmap>
#include <QPen>
#include <QTimer>
#include <QtMath>
#include <algorithm>

namespace {
constexpr qreal kZDecor = -2.0;
constexpr qreal kZGrid = 0.0;
constexpr qreal kZUnit = 1.0;
constexpr qreal kZDrag = 2.0;
constexpr int kCombatResolveDelayMs = 2000;
constexpr int kCombatResolveDelayTicks = (kCombatResolveDelayMs + COMBAT_INTERVAL_MS - 1) / COMBAT_INTERVAL_MS;

QString assetPath(const QString& relativePath) {
    const QString appDir = QCoreApplication::applicationDirPath();
    const QString roots[] = {
        QFileInfo(appDir + "/..").canonicalFilePath(),
        QFileInfo(appDir + "/../..").canonicalFilePath(),
        QFileInfo(appDir + "/../../..").canonicalFilePath(),
        appDir
    };
    for (const QString& root : roots) {
        if (root.isEmpty()) continue;
        const QString candidate = root + "/" + relativePath;
        if (QFileInfo::exists(candidate)) return candidate;
    }
    return {};
}
}

Game::Game(QObject* parent)
    : QObject(parent)
    , m_shop(new Shop(this))
    , m_combat(new Combat(this))
    , m_network(new NetworkManager(this))
    , m_scene(new QGraphicsScene(this))
    , m_combatTimer(new QTimer(this))
{
    // Forward Shop signals
    connect(m_shop, &Shop::goldChanged,     this, &Game::goldChanged);
    connect(m_shop, &Shop::hpChanged,       this, &Game::hpChanged);
    connect(m_shop, &Shop::popCapChanged,   this, &Game::popCapChanged);
    connect(m_shop, &Shop::roundChanged,    this, &Game::roundChanged);
    connect(m_shop, &Shop::shopRefreshed,   this, &Game::shopRefreshed);
    connect(m_shop, &Shop::equipPoolChanged,this, &Game::equipPoolChanged);
    connect(m_shop, &Shop::message,         this, &Game::message);

    connect(m_combatTimer, &QTimer::timeout, this, &Game::onCombatTick);
    connect(m_network, &NetworkManager::messageReceived, this, &Game::onNetworkMessage);
    connect(m_network, &NetworkManager::statusChanged, this, [this](const QString& status){
        emit networkStatusChanged(status);
        emit message(status);
    });
    connect(m_network, &NetworkManager::connected, this, [this]{
        emit networkStatusChanged(QString::fromUtf8("局域网连接成功。"));
        sendLanSnapshot();
    });
    connect(m_network, &NetworkManager::disconnected, this, [this]{
        resetLanReady();
        m_lanCombat = false;
        emit networkStatusChanged(QString::fromUtf8("局域网连接已断开。"));
    });
}

Game::~Game() {
    m_combatTimer->stop();
    qDeleteAll(m_units);
    m_units.clear();
}

void Game::initialize() {
    buildScene();
    // Start with a few starter units on bench
    Unit* u1 = UnitFactory::create("Fighter");
    Unit* u2 = UnitFactory::create("Archer");
    Unit* u3 = UnitFactory::create("Mage");
    m_units.append(u1);
    m_units.append(u2);
    m_units.append(u3);
    m_board.addToBench(u1, 0);
    m_board.addToBench(u2, 1);
    m_board.addToBench(u3, 2);
    for (Unit* u : m_units) addUnitToScene(u);
    syncFromBoard();
}

void Game::reset() {
    m_combatTimer->stop();
    m_phase = GamePhase::Prep;
    m_pendingEquip = -1;
    m_playerWins = 0;
    m_playerLosses = 0;
    m_gameFinished = false;
    m_lanCombat = false;
    resetLanReady();
    m_pendingCombatResolve = false;
    m_pendingCombatPlayerWon = false;
    m_combatResolveDelayTicks = 0;
    m_shop->resetEconomy();
    m_board.clearAll();
    qDeleteAll(m_units);
    m_units.clear();
    // Scene clear deletes all QGraphicsItems including UnitItems
    m_unitItems.clear();
    m_effectItems.clear();
    m_unitItemById.clear();
    // Re-create starter units
    Unit* u1 = UnitFactory::create("Fighter");
    Unit* u2 = UnitFactory::create("Archer");
    Unit* u3 = UnitFactory::create("Mage");
    m_units.append(u1);
    m_units.append(u2);
    m_units.append(u3);
    m_board.addToBench(u1, 0);
    m_board.addToBench(u2, 1);
    m_board.addToBench(u3, 2);
    buildScene();
    for (Unit* u : m_units) addUnitToScene(u);
    syncFromBoard();
    emit phaseChanged(m_phase);
    emit goldChanged(m_shop->gold());
    emit hpChanged(m_shop->hp());
    emit scoreChanged(m_playerWins, m_playerLosses);
    emit boardChanged();
}

bool Game::startLanHost(quint16 port) {
    m_gameMode = GameMode::LanHost;
    resetLanReady();
    const bool ok = m_network->host(port);
    if (ok) emit networkStatusChanged(QString::fromUtf8("主机模式：等待玩家加入..."));
    return ok;
}

void Game::joinLanGame(const QString& host, quint16 port) {
    m_gameMode = GameMode::LanClient;
    resetLanReady();
    m_network->join(host, port);
}

void Game::leaveLanGame() {
    m_network->disconnectFromPeer();
    m_gameMode = GameMode::SinglePlayer;
    m_lanCombat = false;
    resetLanReady();
    emit networkStatusChanged(QString::fromUtf8("已退出局域网模式。"));
}

bool Game::isLanConnected() const {
    return m_network && m_network->isConnected();
}

void Game::setLanReady(bool ready) {
    if (m_gameMode == GameMode::SinglePlayer || !isLanConnected()) {
        emit message(QString::fromUtf8("请先创建或加入局域网房间。"));
        return;
    }
    if (m_phase != GamePhase::Prep) {
        emit message(QString::fromUtf8("只有准备阶段可以切换 PvP 准备状态。"));
        return;
    }
    if (m_board.playerBoardCount() == 0) {
        emit message(QString::fromUtf8("请先把单位放到棋盘上。"));
        return;
    }
    m_localReady = ready;
    emit lanReadyChanged(m_localReady, m_remoteReady);
    QJsonObject payload;
    payload["ready"] = ready;
    payload["snapshot"] = createLocalSnapshot();
    m_network->sendMessage("ready", payload);
    emit message(ready ? QString::fromUtf8("已准备，等待对方...") : QString::fromUtf8("已取消 PvP 准备。"));
    startLanCombatIfReady();
}

void Game::resetLanReady() {
    m_localReady = false;
    m_remoteReady = false;
    emit lanReadyChanged(m_localReady, m_remoteReady);
}

QJsonObject Game::createLocalSnapshot() const {
    QJsonObject root;
    root["gold"] = m_shop->gold();
    root["hp"] = m_shop->hp();
    root["popCap"] = m_shop->popCap();
    root["round"] = m_shop->round();

    QJsonArray boardArr;
    for (Unit* u : m_board.playerBoardUnits()) {
        if (u) boardArr.append(u->toJson());
    }
    root["board"] = boardArr;

    QJsonArray benchArr;
    for (int i = 0; i < BENCH_SIZE; ++i) {
        Unit* u = m_board.getAtBench(i);
        if (!u) continue;
        QJsonObject obj = u->toJson();
        obj["benchSlot"] = i;
        benchArr.append(obj);
    }
    root["bench"] = benchArr;

    QJsonArray shopArr;
    for (Unit* u : m_shop->offeredUnits())
        shopArr.append(u ? u->typeName() : QString());
    root["shopSlots"] = shopArr;

    QJsonArray equipArr;
    for (const Equipment& eq : m_shop->equipPool())
        equipArr.append(static_cast<int>(eq.type));
    root["equipPool"] = equipArr;
    return root;
}

QVector<Unit*> Game::createRemoteEnemiesFromSnapshot() const {
    QVector<Unit*> enemies;
    const QJsonArray boardArr = m_remoteSnapshot.value("board").toArray();
    for (const QJsonValue& value : boardArr) {
        QJsonObject obj = value.toObject();
        QPoint remotePos(obj.value("posX").toInt(-1), obj.value("posY").toInt(-1));
        const int mirroredY = qBound(0, BOARD_ROWS - 1 - remotePos.y(), PLAYER_ROW - 1);
        obj["posX"] = qBound(0, remotePos.x(), BOARD_COLS - 1);
        obj["posY"] = mirroredY;
        obj["owner"] = QStringLiteral("Enemy");
        Unit* enemy = UnitFactory::fromJson(obj);
        if (enemy) enemies.append(enemy);
    }
    return enemies;
}

void Game::sendLanSnapshot() {
    if (m_gameMode == GameMode::SinglePlayer || !isLanConnected()) return;
    QJsonObject payload;
    payload["snapshot"] = createLocalSnapshot();
    m_network->sendMessage("snapshot", payload);
}

void Game::startLanCombatIfReady() {
    if (m_gameMode != GameMode::LanHost) return;
    if (!m_localReady || !m_remoteReady) return;
    if (m_phase != GamePhase::Prep) return;
    if (m_board.playerBoardCount() == 0 || m_remoteSnapshot.value("board").toArray().isEmpty()) return;

    m_network->sendMessage("startCombat", QJsonObject{{"snapshot", createLocalSnapshot()}});
    m_phase = GamePhase::Combat;
    m_lanCombat = true;
    m_pendingCombatResolve = false;
    m_pendingCombatPlayerWon = false;
    m_combatResolveDelayTicks = 0;
    emit phaseChanged(m_phase);

    QVector<Unit*> enemies = createRemoteEnemiesFromSnapshot();
    m_combat->preparePvP(m_board, enemies);
    for (Unit* u : m_combat->allUnits()) {
        if (u && u->owner() == Owner::EnemyCtrl)
            addUnitToScene(u);
    }
    syncFromBoard();
    emit boardChanged();
    m_combatTimer->start(COMBAT_INTERVAL_MS);
    emit message(QString::fromUtf8("局域网 PvP 战斗开始！"));
}

void Game::onNetworkMessage(const QString& type, const QJsonObject& payload) {
    if (type == "snapshot") {
        m_remoteSnapshot = payload.value("snapshot").toObject();
        emit networkStatusChanged(QString::fromUtf8("已收到对方阵容快照。"));
    } else if (type == "ready") {
        m_remoteReady = payload.value("ready").toBool(false);
        if (payload.contains("snapshot"))
            m_remoteSnapshot = payload.value("snapshot").toObject();
        emit lanReadyChanged(m_localReady, m_remoteReady);
        emit message(m_remoteReady ? QString::fromUtf8("对方已准备。") : QString::fromUtf8("对方取消准备。"));
        startLanCombatIfReady();
    } else if (type == "startCombat") {
        if (m_gameMode != GameMode::LanClient || m_phase != GamePhase::Prep) return;
        if (payload.contains("snapshot"))
            m_remoteSnapshot = payload.value("snapshot").toObject();
        m_phase = GamePhase::Combat;
        m_lanCombat = true;
        m_pendingCombatResolve = false;
        m_pendingCombatPlayerWon = false;
        m_combatResolveDelayTicks = 0;
        emit phaseChanged(m_phase);
        QVector<Unit*> enemies = createRemoteEnemiesFromSnapshot();
        m_combat->preparePvP(m_board, enemies);
        for (Unit* u : m_combat->allUnits()) {
            if (u && u->owner() == Owner::EnemyCtrl)
                addUnitToScene(u);
        }
        syncFromBoard();
        emit boardChanged();
        m_combatTimer->start(COMBAT_INTERVAL_MS);
        emit message(QString::fromUtf8("局域网 PvP 战斗开始！"));
    } else if (type == "combatResult") {
        emit message(payload.value("playerWon").toBool() ? QString::fromUtf8("对方结算：你胜利。") : QString::fromUtf8("对方结算：你失败。"));
    }
}

// ── Phase control ──────────────────────────────────────────────────────────

void Game::startCombat() {
    if (m_gameMode != GameMode::SinglePlayer) {
        emit message(QString::fromUtf8("局域网 PvP 请使用“准备 PvP”，双方准备后自动开战。"));
        return;
    }
    if (m_gameFinished) {
        emit message(QString::fromUtf8("本局游戏已结束，请重置后开始新的一局。"));
        return;
    }
    if (m_phase != GamePhase::Prep) return;
    if (m_board.playerBoardCount() == 0) {
        emit message(QString::fromUtf8("请先把单位放到棋盘上！"));
        return;
    }
    m_phase = GamePhase::Combat;
    m_pendingCombatResolve = false;
    m_pendingCombatPlayerWon = false;
    m_combatResolveDelayTicks = 0;
    emit phaseChanged(m_phase);

    m_combat->prepare(m_board, m_shop->round());
    for (Unit* u : m_combat->allUnits()) {
        if (u && u->owner() == Owner::EnemyCtrl)
            addUnitToScene(u);
    }
    syncFromBoard();
    emit boardChanged();
    m_combatTimer->start(COMBAT_INTERVAL_MS);
    emit message(QString::fromUtf8("战斗开始！"));
}

void Game::onCombatTick() {
    if (m_pendingCombatResolve) {
        syncFromBoard();
        emit boardChanged();
        if (--m_combatResolveDelayTicks <= 0)
            finishCombatResolve();
        return;
    }

    CombatResult result = m_combat->tick(m_board);
    syncFromBoard();
    emit boardChanged();

    if (result == CombatResult::Ongoing) return;

    // Keep the combat timer alive briefly after the logical result so the last
    // hit, death state, floating damage numbers and projectiles can render
    // instead of freezing and jumping straight to the result dialog.
    m_pendingCombatResolve = true;
    m_pendingCombatPlayerWon = (result == CombatResult::PlayerWon);
    m_combatResolveDelayTicks = kCombatResolveDelayTicks;
    m_phase = GamePhase::Resolve;
    emit phaseChanged(m_phase);
    emit message(QString::fromUtf8("一方阵营已全部倒下，2 秒后进入结算..."));
}

void Game::finishCombatResolve() {
    m_pendingCombatResolve = false;
    m_combatResolveDelayTicks = 0;
    m_combatTimer->stop();
    clearVisualEffects();

    bool playerWon = m_pendingCombatPlayerWon;

    for (Unit* u : m_combat->allUnits()) {
        if (u && u->owner() == Owner::EnemyCtrl)
            removeUnitFromScene(u);
    }
    m_combat->cleanup(m_board);
    for (Unit* u : m_units) {
        if (!m_board.isOnBoard(u)) continue;
        u->resetForCombat();
        if (UnitItem* item = findUnitItem(u->id()))
            item->resetVisualState();
    }
    syncFromBoard();
    emit boardChanged();

    if (playerWon) ++m_playerWins;
    else ++m_playerLosses;
    emit scoreChanged(m_playerWins, m_playerLosses);
    if (m_lanCombat && isLanConnected()) {
        m_network->sendMessage("combatResult", QJsonObject{{"playerWon", playerWon}});
    }

    RoundRewardInfo rewardInfo = m_shop->resolveRound(playerWon);

    if (m_shop->hp() <= 0) {
        m_gameFinished = true;
        emit gameOver(false);
        return;
    }

    if (m_playerWins + m_playerLosses >= MAX_MATCH_ROUNDS) {
        m_gameFinished = true;
        emit gameOver(m_playerWins >= m_playerLosses);
        return;
    }

    m_phase = GamePhase::Prep;
    m_lanCombat = false;
    resetLanReady();
    emit phaseChanged(m_phase);
    emit synergyChanged();
    emit roundResolved(playerWon, rewardInfo.roundBefore, rewardInfo.goldGained, rewardInfo.hpLost, rewardInfo.detail);
    emit message(playerWon
        ? QString::fromUtf8("胜利！进入下一轮准备阶段。")
        : QString::fromUtf8("失败！扣血，进入下一轮准备阶段。"));
}

// ── Actions ────────────────────────────────────────────────────────────────

void Game::buyUnit(int shopSlot) {
    if (m_phase != GamePhase::Prep) return;
    if (m_board.isBenchFull()) {
        emit message(QString::fromUtf8("备战区已满！"));
        return;
    }
    Unit* u = m_shop->buySlot(shopSlot);
    if (!u) {
        emit message(QString::fromUtf8("金币不足！"));
        return;
    }
    m_units.append(u);
    m_board.addToBench(u);
    addUnitToScene(u);
    syncFromBoard();
    emit boardChanged();
    checkStarMerge();
    resetLanReady();
    sendLanSnapshot();
}

void Game::refreshShop() {
    if (m_phase != GamePhase::Prep) return;
    if (!m_shop->refreshShop()) {
        emit message(QString::fromUtf8("金币不足（刷新费用: 2）！"));
        return;
    }
    resetLanReady();
    sendLanSnapshot();
}

void Game::upgradePopCap() {
    if (m_phase != GamePhase::Prep) return;
    if (!m_shop->upgradePopCap()) {
        if (m_shop->popCap() < MAX_POP_CAP)
            emit message(QString::fromUtf8("金币不足（升级费用: 4）！"));
        return;
    }
    resetLanReady();
    sendLanSnapshot();
}

void Game::setPendingEquip(int poolIndex) {
    if (m_phase != GamePhase::Prep) return;
    if (poolIndex < 0 || poolIndex >= m_shop->equipPool().size()) return;
    m_pendingEquip = poolIndex;
    const Equipment& eq = m_shop->equipPool()[poolIndex];
    emit message(QString::fromUtf8("已选择 %1，请点击己方单位完成装备").arg(eq.name()));
}

void Game::clearPendingEquip() { m_pendingEquip = -1; }

void Game::hoverUnit(Unit* unit) {
    if (m_phase != GamePhase::Prep || m_dragActive) {
        emit unitHovered(nullptr);
        return;
    }
    emit unitHovered(unit);
}

void Game::equipUnit(int equipPoolIndex, int unitId) {
    if (m_phase != GamePhase::Prep) return;
    Unit* u = findUnitById(unitId);
    if (!u) return;
    if (u->owner() != Owner::PlayerCtrl) {
        emit message(QString::fromUtf8("只能给己方单位装备！"));
        return;
    }
    if (!u->canEquip()) {
        emit message(QString::fromUtf8("该单位装备槽已满！"));
        return;
    }
    Equipment eq = m_shop->takeEquip(equipPoolIndex);
    if (!eq.isValid()) return;
    u->applyEquip(eq);
    clearPendingEquip();
    emit boardChanged();
    emit message(QString::fromUtf8("装备 %1 已给 %2").arg(eq.name(), u->displayName()));
    resetLanReady();
    sendLanSnapshot();
}

void Game::onUnitClicked(int unitId) {
    if (m_pendingEquip >= 0)
        equipUnit(m_pendingEquip, unitId);
}

void Game::onUnitHovered(int unitId) {
    if (m_phase != GamePhase::Prep || m_dragActive) {
        emit unitHovered(nullptr);
        return;
    }
    Unit* u = findUnitById(unitId);
    emit unitHovered(u);
}

void Game::onUnitHoverLeft(int unitId) {
    Q_UNUSED(unitId);
    emit unitHovered(nullptr);
}

void Game::sellBenchUnit(int benchSlot) {
    if (m_phase != GamePhase::Prep) return;
    Unit* u = m_board.getAtBench(benchSlot);
    if (!u) return;
    m_board.removeFromBench(u);
    removeUnitFromScene(u);
    m_units.removeAll(u);
    // Refund half cost
    m_shop->addGold(1);
    delete u;
    emit boardChanged();
}

// ── Drag / drop ────────────────────────────────────────────────────────────

void Game::handleDragStarted(int unitId, const QPoint& sourceGrid, const QPointF&) {
    if (m_phase != GamePhase::Prep) return;
    m_dragActive   = true;
    emit unitHovered(nullptr);
    m_activeUnitId = unitId;
    m_sourceGrid   = sourceGrid;
    UnitItem* item = findUnitItem(unitId);
    if (item) item->setZValue(kZDrag);
}

void Game::handleDragMoved(int unitId, const QPoint&, const QPointF& scenePos) {
    if (!m_dragActive) return;
    clearGridHighlights();
    QPoint target = worldToGrid(scenePos);
    GridItem* gi  = findGridItem(target);
    if (!gi) return;
    gi->setHoverActive(true);
    if (canDrop(unitId, m_sourceGrid, target))
        gi->setDropActive(true);
}

void Game::handleDropCommand(int unitId, const QPoint& sourceGrid, const QPointF& scenePos) {
    if (!m_dragActive) return;
    clearGridHighlights();

    QPoint target = worldToGrid(scenePos);
    if (canDrop(unitId, sourceGrid, target))
        applyDrop(unitId, sourceGrid, target);

    UnitItem* item = findUnitItem(m_activeUnitId);
    if (item) item->setZValue(kZUnit);

    m_dragActive   = false;
    m_activeUnitId = -1;
    m_sourceGrid   = QPoint(-1,-1);

    syncFromBoard();
    emit boardChanged();
    emit synergyChanged();
    resetLanReady();
    sendLanSnapshot();
}

bool Game::canDrop(int unitId, const QPoint& src, const QPoint& dst) const {
    if (!m_board.isValidPosition(dst) && !isBenchPoint(dst)) return false;
    if (src == dst) return false;

    Unit* unit = findUnitById(unitId);
    if (!unit) return false;

    bool srcBoard = m_board.isValidPosition(src);
    bool srcBench = isBenchPoint(src);
    bool dstBoard = m_board.isValidPosition(dst);
    bool dstBench = isBenchPoint(dst);

    // Can only move to player half board cells
    if (dstBoard && !m_board.isPlayerHalf(dst)) return false;

    // Bench -> Board: check pop cap
    if (srcBench && dstBoard) {
        bool dstOccupied = m_board.hasUnitAt(dst);
        if (!dstOccupied && m_board.playerBoardCount() >= m_shop->popCap())
            return false;
    }

    // Board -> Board: must be player half
    if (srcBoard && !m_board.isPlayerHalf(src)) return false;

    return true;
}

void Game::applyDrop(int unitId, const QPoint& src, const QPoint& dst) {
    Unit* unit = findUnitById(unitId);
    if (!unit) return;

    bool srcBoard = m_board.isValidPosition(src) && !isBenchPoint(src);
    bool srcBench = isBenchPoint(src);
    bool dstBoard = m_board.isValidPosition(dst) && !isBenchPoint(dst);
    bool dstBench = isBenchPoint(dst);

    Unit* dstUnit = dstBoard ? m_board.getUnitAt(dst)
                             : (dstBench ? m_board.getAtBench(dst.x()) : nullptr);

    // Remove unit from source
    if (srcBoard) m_board.removeUnit(unit);
    else if (srcBench) m_board.removeFromBench(unit);

    // Handle destination
    if (dstUnit) {
        // Swap: remove dst unit, put it in source
        if (dstBoard)  m_board.removeUnit(dstUnit);
        else if (dstBench) m_board.removeFromBench(dstUnit);

        if (srcBoard)  m_board.addUnit(dstUnit, src);
        else if (srcBench) m_board.addToBench(dstUnit, src.x());
    }

    // Place unit at destination
    if (dstBoard)  m_board.addUnit(unit, dst);
    else if (dstBench) m_board.addToBench(unit, dst.x());
}

// ── Star merge check ───────────────────────────────────────────────────────

void Game::checkStarMerge() {
    bool merged = true;
    while (merged) {
        merged = false;
        const QStringList types = UnitFactory::allTypes();
        for (const QString& type : types) {
            for (int star = 1; star < MAX_STAR; ++star) {
                QVector<Unit*> matching;
                for (Unit* u : m_units)
                    if (u->typeName() == type && u->starLevel() == star)
                        matching.append(u);
                if (matching.size() >= MERGE_COUNT) {
                    doMerge(type, star);
                    merged = true;
                    break;
                }
            }
            if (merged) break;
        }
    }
}

void Game::doMerge(const QString& typeName, int starLevel) {
    QVector<Unit*> matching;
    for (Unit* u : m_units)
        if (u->typeName() == typeName && u->starLevel() == starLevel)
            matching.append(u);
    if (matching.size() < MERGE_COUNT) return;

    // Prefer keeping a unit already on the board so star-up does not look like
    // a field unit disappeared into the bench.
    Unit* survivor = nullptr;
    for (Unit* u : matching) {
        if (m_board.isOnBoard(u)) { survivor = u; break; }
    }
    if (!survivor) survivor = matching[0];

    const bool onBoard = m_board.isOnBoard(survivor);
    const QPoint pos = onBoard ? m_board.positionOf(survivor) : QPoint(-1,-1);
    const int benchSlot = m_board.isOnBench(survivor) ? m_board.benchSlotOf(survivor) : -1;

    QVector<Equipment> transferEquips;
    for (int i = 0; i < MERGE_COUNT; ++i) {
        Unit* u = matching[i];
        if (u != survivor) {
            for (int slot = 0; slot < u->equipSlots(); ++slot) {
                const Equipment& eq = u->equip(slot);
                if (eq.isValid()) transferEquips.append(eq);
            }
        }
        if (m_board.isOnBoard(u)) m_board.removeUnit(u);
        else if (m_board.isOnBench(u)) m_board.removeFromBench(u);
    }

    // Upgrade survivor before equipment transfer so the new slot is available.
    survivor->setStarLevel(starLevel + 1);
    for (const Equipment& eq : transferEquips) {
        if (!survivor->canEquip()) break;
        survivor->applyEquip(eq);
    }
    survivor->resetForCombat();

    for (int i = 0; i < MERGE_COUNT; ++i) {
        Unit* u = matching[i];
        if (u == survivor) continue;
        removeUnitFromScene(u);
        m_units.removeAll(u);
        delete u;
    }

    if (onBoard) m_board.addUnit(survivor, pos);
    else if (benchSlot >= 0) m_board.addToBench(survivor, benchSlot);
    else m_board.addToBench(survivor);
    if (UnitItem* item = findUnitItem(survivor->id()))
        item->resetVisualState();

    syncFromBoard();
    emit boardChanged();
    emit message(QString::fromUtf8("%1 升级为 %2 星！生命、攻击和回蓝大幅提升。")
        .arg(survivor->displayName())
        .arg(survivor->starLevel()));
}

// ── Save / Load ────────────────────────────────────────────────────────────

bool Game::saveGame(const QString& path) { return SaveLoad::save(*this, path); }
bool Game::loadGame(const QString& path) { return SaveLoad::load(*this, path); }

// ── Scene building ─────────────────────────────────────────────────────────

void Game::spawnVisualEffects() {
    if (m_phase != GamePhase::Combat) return;
    for (Unit* source : m_combat->allUnits()) {
        if (!source) continue;
        const QVector<VisualEffectEvent> events = source->takeVisualEffects();
        for (const VisualEffectEvent& ev : events) {
            Unit* src = findUnitById(ev.sourceId);
            if (!src) src = source;
            Unit* dst = findUnitById(ev.targetId);
            if (!dst) {
                for (Unit* u : m_combat->allUnits()) {
                    if (u && u->id() == ev.targetId) { dst = u; break; }
                }
            }
            if (!src || !dst) continue;
            UnitItem* srcItem = findUnitItem(src->id());
            UnitItem* dstItem = findUnitItem(dst->id());
            if (!srcItem || !dstItem) continue;

            EffectItem::Type type = EffectItem::Type::Arrow;
            switch (ev.type) {
            case VisualEffectType::Arrow:        type = EffectItem::Type::Arrow; break;
            case VisualEffectType::Frost:        type = EffectItem::Type::Frost; break;
            case VisualEffectType::Holy:         type = EffectItem::Type::Holy; break;
            case VisualEffectType::HealBurst:    type = EffectItem::Type::HealBurst; break;
            case VisualEffectType::CastWarrior:  type = EffectItem::Type::CastWarrior; break;
            case VisualEffectType::CastMage:     type = EffectItem::Type::CastMage; break;
            case VisualEffectType::CastRanger:   type = EffectItem::Type::CastRanger; break;
            case VisualEffectType::CastKnight:   type = EffectItem::Type::CastKnight; break;
            case VisualEffectType::CastHealer:   type = EffectItem::Type::CastHealer; break;
            case VisualEffectType::CastAssassin: type = EffectItem::Type::CastAssassin; break;
            }

            QPointF start = srcItem->scenePos() + QPointF(0, -18);
            QPointF end = dstItem->scenePos() + QPointF(0, -18);
            if (type == EffectItem::Type::HealBurst)
                start = end;
            auto* item = new EffectItem(type, start, end);
            item->setZValue(kZDrag + 1.0);
            m_scene->addItem(item);
            m_effectItems.push_back(item);
        }
    }
}

void Game::advanceVisualEffects() {
    for (int i = static_cast<int>(m_effectItems.size()) - 1; i >= 0; --i) {
        EffectItem* item = m_effectItems[i];
        if (!item || !item->advanceFrame()) {
            if (item) {
                m_scene->removeItem(item);
                delete item;
            }
            m_effectItems.erase(m_effectItems.begin() + i);
        }
    }
}

void Game::clearVisualEffects() {
    for (EffectItem* item : m_effectItems) {
        if (!item) continue;
        m_scene->removeItem(item);
        delete item;
    }
    m_effectItems.clear();
}

void Game::buildScene() {
    m_scene->clear();
    m_gridItems.clear();
    // Note: unit items are managed separately

    QRectF totalBounds;
    bool first = true;

    QRectF boardBounds;
    bool firstBoardCell = true;

    // Board cells
    for (int row = 0; row < BOARD_ROWS; ++row) {
        for (int col = 0; col < BOARD_COLS; ++col) {
            const QPolygonF poly = cellHexPolygon(row, col);
            GridItem* gi = new GridItem(row, col, poly);
            gi->setZValue(kZGrid);
            gi->setBaseColor(row < PLAYER_ROW ? QColor(95,55,65,150) : QColor(52,68,104,150));
            m_scene->addItem(gi);
            m_gridItems.push_back(gi);
            QRectF b = gi->boundingRect().translated(gi->pos());
            totalBounds = first ? b : totalBounds.united(b);
            boardBounds = firstBoardCell ? b : boardBounds.united(b);
            first = false;
            firstBoardCell = false;
        }
    }

    if (!boardBounds.isNull()) {
        const QRectF arena = boardBounds.adjusted(-18, -20, 18, 20);
        QLinearGradient arenaGradient(arena.topLeft(), arena.bottomRight());
        arenaGradient.setColorAt(0.0, QColor(45, 30, 58, 128));
        arenaGradient.setColorAt(0.5, QColor(17, 28, 50, 152));
        arenaGradient.setColorAt(1.0, QColor(42, 22, 36, 128));
        auto* arenaBg = m_scene->addRect(arena, QPen(QColor(80, 90, 150, 90), 2), arenaGradient);
        arenaBg->setZValue(kZDecor);
        arenaBg->setAcceptedMouseButtons(Qt::NoButton);

        auto* glow = m_scene->addEllipse(arena.adjusted(80, 40, -80, -40),
            QPen(QColor(128, 180, 255, 34), 3), QBrush(QColor(110, 150, 255, 18)));
        glow->setZValue(kZDecor + 0.1);
        glow->setAcceptedMouseButtons(Qt::NoButton);

        const qreal splitY = (gridToWorld(PLAYER_ROW - 1, 0).y() + gridToWorld(PLAYER_ROW, 0).y()) * 0.5;
        auto* divide = m_scene->addLine(arena.left() + 16, splitY, arena.right() - 16, splitY,
            QPen(QColor(255, 210, 110, 120), 2, Qt::DashLine));
        divide->setZValue(kZDecor + 0.2);
        divide->setAcceptedMouseButtons(Qt::NoButton);

        auto addLabel = [this](const QString& text, const QPointF& pos, const QColor& color) {
            auto* label = m_scene->addText(text);
            QFont font = label->font();
            font.setPointSize(14);
            font.setBold(true);
            font.setLetterSpacing(QFont::AbsoluteSpacing, 2.0);
            label->setFont(font);
            label->setDefaultTextColor(color);
            label->setZValue(kZGrid + 0.35);
            label->setPos(pos);
            label->setAcceptedMouseButtons(Qt::NoButton);
            return label;
        };
        addLabel("ENEMY FIELD", QPointF(arena.left() + 20, arena.top() + 12), QColor(255, 118, 118, 145));
        addLabel("PLAYER FIELD", QPointF(arena.right() - 205, arena.bottom() - 36), QColor(105, 220, 255, 155));

        for (int i = 0; i < 9; ++i) {
            const qreal x = arena.left() + 48 + i * 76;
            const qreal y = arena.top() + 28 + (i % 3) * 56;
            auto* sigil = m_scene->addEllipse(QRectF(x, y, 10, 10), QPen(Qt::NoPen), QBrush(QColor(255, 212, 122, 55)));
            sigil->setZValue(kZDecor + 0.2);
            sigil->setAcceptedMouseButtons(Qt::NoButton);
        }
    }

    QRectF benchBounds;
    bool firstBenchCell = true;
    // Bench cells (row = BOARD_ROWS+1 visually)
    for (int slot = 0; slot < BENCH_SIZE; ++slot) {
        QPointF center = benchSlotToWorld(slot);
        QPolygonF poly;
        poly << QPointF(center.x()-38, center.y()-38)
             << QPointF(center.x()+38, center.y()-38)
             << QPointF(center.x()+38, center.y()+38)
             << QPointF(center.x()-38, center.y()+38);
        GridItem* gi = new GridItem(BENCH_ROW, slot, poly);
        gi->setZValue(kZGrid);
        gi->setBaseColor(QColor(46, 78, 58, 92));
        m_scene->addItem(gi);
        m_gridItems.push_back(gi);
        const QRectF b(center.x()-40, center.y()-40, 80, 80);
        benchBounds = firstBenchCell ? b : benchBounds.united(b);
        totalBounds = totalBounds.united(b);
        firstBenchCell = false;
    }

    if (!benchBounds.isNull()) {
        const QRectF benchPanel = benchBounds.adjusted(-18, -48, 18, 22);
        QLinearGradient benchGradient(benchPanel.topLeft(), benchPanel.bottomLeft());
        benchGradient.setColorAt(0.0, QColor(31, 56, 42, 170));
        benchGradient.setColorAt(1.0, QColor(17, 28, 28, 205));
        auto* benchBg = m_scene->addRect(benchPanel, QPen(QColor(88, 150, 105, 95), 2), benchGradient);
        benchBg->setZValue(kZDecor);
        benchBg->setAcceptedMouseButtons(Qt::NoButton);

        auto* benchLabel = m_scene->addText("BENCH");
        QFont font = benchLabel->font();
        font.setPointSize(12);
        font.setBold(true);
        font.setLetterSpacing(QFont::AbsoluteSpacing, 2.0);
        benchLabel->setFont(font);
        benchLabel->setDefaultTextColor(QColor(142, 238, 164, 145));
        benchLabel->setPos(benchPanel.left() + 16, benchPanel.top() + 10);
        benchLabel->setZValue(kZGrid + 0.35);
        benchLabel->setAcceptedMouseButtons(Qt::NoButton);
    }

    const QString bgPath = assetPath(QStringLiteral("assets/backgrounds/arena_background.png"));
    if (!bgPath.isEmpty()) {
        QPixmap bg(bgPath);
        if (!bg.isNull()) {
            const QRectF bgTargetRect = totalBounds.adjusted(-36, -48, 36, 52);
            const QPixmap scaledBg = bg.scaled(bgTargetRect.size().toSize(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
            auto* bgItem = m_scene->addPixmap(scaledBg);
            bgItem->setZValue(kZDecor - 10.0);
            bgItem->setPos(boardBounds.center().x() - scaledBg.width() * 0.5,
                           bgTargetRect.center().y() - scaledBg.height() * 0.5);
            bgItem->setOpacity(0.58);
            bgItem->setAcceptedMouseButtons(Qt::NoButton);
        }
    }

    m_scene->setSceneRect(totalBounds.adjusted(-22, -24, 22, 36));
}

void Game::addUnitToScene(Unit* unit) {
    if (!unit) return;
    UnitItem* ui = new UnitItem(unit);
    ui->setZValue(kZUnit);
    m_scene->addItem(ui);
    m_unitItems.push_back(ui);
    m_unitItemById[unit->id()] = ui;

    connect(ui, &UnitItem::dragStarted, this, &Game::handleDragStarted);
    connect(ui, &UnitItem::dragMoved,   this, &Game::handleDragMoved);
    connect(ui, &UnitItem::dragDropped, this, &Game::handleDropCommand);
    connect(ui, &UnitItem::unitClicked, this, &Game::onUnitClicked);
    connect(ui, &UnitItem::unitHovered, this, &Game::onUnitHovered);
    connect(ui, &UnitItem::unitHoverLeft, this, &Game::onUnitHoverLeft);
    connect(ui, &UnitItem::equipDropped, this, [this](int unitId, int equipSlot){ equipUnit(equipSlot, unitId); });
}

void Game::removeUnitFromScene(Unit* unit) {
    if (!unit) return;
    auto it = m_unitItemById.find(unit->id());
    if (it == m_unitItemById.end()) return;
    UnitItem* ui = it->second;
    m_scene->removeItem(ui);
    m_unitItems.erase(std::remove(m_unitItems.begin(), m_unitItems.end(), ui), m_unitItems.end());
    m_unitItemById.erase(it);
    delete ui;
}

void Game::syncFromBoard() {
    clearGridHighlights();

    const bool smoothCombatMovement = (m_phase == GamePhase::Combat || m_pendingCombatResolve);
    if (smoothCombatMovement)
        spawnVisualEffects();

    for (UnitItem* item : m_unitItems) {
        if (!item || !item->unit()) continue;
        Unit* u = item->unit();

        if (m_board.isOnBoard(u)) {
            QPoint pos = m_board.positionOf(u);
            item->setVisible(true);
            item->setGridPos(pos);
            const QPointF unitWorld = gridToWorld(pos.y(), pos.x());
            if (smoothCombatMovement)
                item->setTargetScenePos(unitWorld);
            else
                item->snapToScenePos(unitWorld);
            if (Unit* target = u->target()) {
                const QPoint targetPos = target->position();
                const QPointF targetWorld = gridToWorld(targetPos.y(), targetPos.x());
                item->setFacingLeft(targetWorld.x() < unitWorld.x());
            }
            item->setZValue(kZUnit);
        } else if (m_board.isOnBench(u)) {
            int slot = m_board.benchSlotOf(u);
            item->setVisible(true);
            item->setGridPos(QPoint(slot, BENCH_ROW));
            item->snapToScenePos(benchSlotToWorld(slot));
            item->setZValue(kZUnit);
        } else {
            item->setVisible(false);
        }

        item->advanceAnimation(smoothCombatMovement && m_board.isOnBoard(u));
    }

    advanceVisualEffects();
}

void Game::clearGridHighlights() {
    for (GridItem* gi : m_gridItems) {
        if (gi) { gi->setHoverActive(false); gi->setDropActive(false); }
    }
}

// ── Coordinate math ────────────────────────────────────────────────────────

QPointF Game::gridToWorld(int row, int col) const {
    const qreal colSpacing = m_radius * qSqrt(3.0);
    const qreal xOffset    = (row % 2 == 0) ? colSpacing * 0.5 : 0.0;
    return QPointF(xOffset + col * colSpacing, row * m_rowSpacing);
}

QPoint Game::worldToGrid(const QPointF& world) const {
    // Check bench first
    for (int slot = 0; slot < BENCH_SIZE; ++slot) {
        QPointF c = benchSlotToWorld(slot);
        if (qAbs(world.x()-c.x()) < 42 && qAbs(world.y()-c.y()) < 42)
            return QPoint(slot, BENCH_ROW);
    }
    // Board
    QPoint best(-1,-1);
    qreal  bestD = 1e18;
    for (int row = 0; row < m_rows; ++row) {
        for (int col = 0; col < m_cols; ++col) {
            QPointF c = gridToWorld(row, col);
            qreal dx  = world.x()-c.x(), dy = world.y()-c.y();
            qreal d   = dx*dx + dy*dy;
            if (d < bestD) { bestD = d; best = QPoint(col, row); }
        }
    }
    return best;
}

QPolygonF Game::cellHexPolygon(int row, int col) const {
    QPointF center = gridToWorld(row, col);
    QPolygonF poly;
    for (int i = 0; i < 6; ++i) {
        qreal a = qDegreesToRadians(60.0*i - 90.0);
        poly.append(QPointF(center.x() + m_radius*qCos(a),
                            center.y() + m_radius*qSin(a)));
    }
    return poly;
}

QPointF Game::benchSlotToWorld(int slot) const {
    const qreal benchY  = BOARD_ROWS * m_rowSpacing + 74.0;
    const qreal spacing = m_radius * qSqrt(3.0);
    return QPointF(spacing * 0.25 + slot * spacing, benchY);
}

// ── Lookups ────────────────────────────────────────────────────────────────

Unit* Game::findUnitById(int id) const {
    for (Unit* u : m_units) if (u && u->id() == id) return u;
    return nullptr;
}

GridItem* Game::findGridItem(const QPoint& gridPos) const {
    for (GridItem* gi : m_gridItems)
        if (gi && gi->gridPos() == gridPos) return gi;
    return nullptr;
}

UnitItem* Game::findUnitItem(int unitId) const {
    auto it = m_unitItemById.find(unitId);
    return (it == m_unitItemById.end()) ? nullptr : it->second;
}

QPointF Game::unitScenePos(Unit* unit) const {
    if (!unit) return QPointF();
    UnitItem* item = findUnitItem(unit->id());
    return item ? item->scenePos() : QPointF();
}
