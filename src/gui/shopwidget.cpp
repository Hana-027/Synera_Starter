#include "gui/shopwidget.h"
#include "core/constants.h"
#include <QCoreApplication>
#include <QFileInfo>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QPixmap>
#include <QVBoxLayout>
#include <QMap>
#include <QEvent>
#include <QMouseEvent>
#include <QDrag>
#include <QMimeData>
#include <QApplication>
#include <QSizePolicy>
#include <QScrollArea>
#include <QFrame>
#include <QImage>
#include <QColor>

//辅助函数，根据相对路径寻找资源文件。它会从程序目录往上尝试多个根目录，找到存在的文件就返回完整路径
static QString assetPath(const QString& relativePath) {
    const QString appDir = QCoreApplication::applicationDirPath();
    const QString roots[] = {
        QFileInfo(appDir + "/..").canonicalFilePath(),
        QFileInfo(appDir + "/../..").canonicalFilePath(),
        QFileInfo(appDir + "/../../..").canonicalFilePath(),
        QCoreApplication::applicationDirPath()
    };
    for (const QString& root : roots) {
        if (root.isEmpty()) continue;
        const QString candidate = root + "/" + relativePath;
        if (QFileInfo::exists(candidate)) return candidate;
    }
    return {};
}

//作用：根据单位类型返回对应头像/立绘资源路径
static QString spriteRelativePathForType(const QString& type) {
    if (type == "Fighter")//死神素材 1
        return "assets/craftpix-reaper-man-chibi-2d-game-sprites/Reaper_Man_1/PNG/PNG Sequences/Slashing in The Air/0_Reaper_Man_Slashing in The Air_005.png";
    if (type == "Mage")//死神素材 2
        return "assets/craftpix-reaper-man-chibi-2d-game-sprites/Reaper_Man_2/PNG/PNG Sequences/Idle/0_Reaper_Man_Idle_000.png";
    if (type == "Archer")//羊人 01
        return "assets/craftpix-satyr-tiny-style-2d-sprites/PNG/Satyr_01/PNG Sequences/Idle/Satyr_01_Idle_000.png";
    if (type == "Knight")//羊人 03
        return "assets/craftpix-satyr-tiny-style-2d-sprites/PNG/Satyr_03/PNG Sequences/Idle/Satyr_03_Idle_000.png";
    if (type == "Priest")//羊人 02
        return "assets/craftpix-satyr-tiny-style-2d-sprites/PNG/Satyr_02/PNG Sequences/Idle/Satyr_02_Idle_000.png";
    if (type == "Assassin")//死神素材 3
        return "assets/craftpix-reaper-man-chibi-2d-game-sprites/Reaper_Man_3/PNG/PNG Sequences/Idle/0_Reaper_Man_Idle_000.png";
    return {};
}

//作用：根据装备枚举返回装备图片路径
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

//作用：返回所有装备类型，用于装备宝库按固定顺序展示
static QVector<EquipType> allEquipTypes() {
    return {
        EquipType::IronSword,
        EquipType::ChainMail,
        EquipType::SpeedGloves,
        EquipType::BlueCrystal,
        EquipType::SoulArmor,
        EquipType::BloodBlade,
        EquipType::FrostCrystal,
    };
}

//作用：把装备图标变成灰色半透明版本，用于显示“未获得装备”
static QPixmap grayPixmap(const QPixmap& src) {
    if (src.isNull()) return src;
    QImage img = src.toImage().convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < img.height(); ++y) {
        QRgb* line = reinterpret_cast<QRgb*>(img.scanLine(y));
        for (int x = 0; x < img.width(); ++x) {
            QColor c = QColor::fromRgba(line[x]);
            const int g = qGray(c.rgb());
            c.setRgb(g, g, g, c.alpha() / 2);
            line[x] = c.rgba();
        }
    }
    return QPixmap::fromImage(img);
}

//根据装备类型加载图标
static QIcon equipmentIconForType(EquipType type, bool owned) {
    const QString path = assetPath(equipmentRelativePath(type));
    if (path.isEmpty()) return QIcon();
    QPixmap pix(path);
    if (!owned) pix = grayPixmap(pix);
    return QIcon(pix);
}

//按钮样式常量
static const QString kBtnStyle =//刷新/升级按钮
    "QPushButton { background:qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #2d365b, stop:1 #151a2e);"
    " color:#edf3ff; border:1px solid #5f70b8; border-radius:10px; padding:5px;"
    " font-size:11px; font-weight:600; }"
    "QPushButton:hover { background:qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #3f4d83, stop:1 #202746); border-color:#9aa8ff; }"
    "QPushButton:pressed { background:#11162a; border-color:#ffd47a; }"
    "QPushButton:disabled { background:#161a26; color:#69718b; border-color:#2c3349; }";

static const QString kShopCardStyle =//英雄商店卡片
    "QPushButton { background:qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #313a61, stop:0.58 #1b2138, stop:1 #121726);"
    " color:#fff1c2; border:1px solid #7b6a3c; border-radius:12px; padding:4px 2px 4px 0px; text-align:left;"
    " font-size:11px; font-weight:bold; }"
    "QPushButton:hover { background:qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #48558d, stop:1 #202845); border-color:#ffd47a; }"
    "QPushButton:pressed { background:#111526; }"
    "QPushButton:disabled { background:#171a25; color:#5f667a; border-color:#30364a; }";

static const QString kEquipCardStyle =//已获得装备卡片
    "QToolButton { background:qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #3c3020, stop:1 #171d31);"
    " color:#f7df9a; border:1px solid #8f6e34; border-radius:10px; padding:3px;"
    " font-size:10px; font-weight:600; }"
    "QToolButton:hover { background:#4a3922; border-color:#ffd47a; }"
    "QToolButton:disabled { background:#181b25; color:#5f667a; border-color:#30364a; }";

static const QString kEquipCardMissingStyle =//未获得装备卡片
    "QToolButton { background:#181b25; color:#777f91; border:1px solid #30364a; border-radius:10px; padding:3px;"
    " font-size:10px; font-weight:600; }"
    "QToolButton:hover { background:#202431; border-color:#566078; }";

//构造函数
ShopWidget::ShopWidget(Game* game, QWidget* parent)
    : QWidget(parent), m_game(game)
{
    //面板基础样式
    setObjectName("shopWidget");
    setMinimumWidth(166);
    setMaximumWidth(190);
    setStyleSheet(R"(
        QWidget#shopWidget {
            background:qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #202842, stop:1 #111626);
            border:1px solid #4b5688;
            border-radius:14px;
        }
    )");

    //主布局
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(6);
    mainLayout->setContentsMargins(8, 8, 8, 8);

    //标题
    auto* shopTitle = new QLabel(QString::fromUtf8("✦ 英雄商店 🛒"), this);
    shopTitle->setAlignment(Qt::AlignCenter);
    shopTitle->setStyleSheet("color:#ffd47a; background:transparent; border:0; font-size:15px; font-weight:bold;");
    mainLayout->addWidget(shopTitle);

    //刷新和升级按钮
    auto* actionRow = new QHBoxLayout();
    actionRow->setSpacing(6);
    auto* refreshBtn = new QPushButton(QString::fromUtf8("刷新 2💰"), this);
    refreshBtn->setStyleSheet(kBtnStyle);
    connect(refreshBtn, &QPushButton::clicked, m_game, &Game::refreshShop);
    actionRow->addWidget(refreshBtn);

    auto* levelBtn = new QPushButton(QString::fromUtf8("升级 4💰"), this);
    levelBtn->setStyleSheet(kBtnStyle);
    connect(levelBtn, &QPushButton::clicked, m_game, &Game::upgradePopCap);
    actionRow->addWidget(levelBtn);
    mainLayout->addLayout(actionRow);

    auto* slotsLayout = new QVBoxLayout();
    slotsLayout->setSpacing(7);
    //商店槽位按钮
    for (int i = 0; i < SHOP_SLOTS; ++i) {
        auto* btn = new QPushButton(this);
        btn->setFixedHeight(82);
        btn->setStyleSheet(kShopCardStyle);
        btn->installEventFilter(this);
        int visibleSlot = i;
        connect(btn, &QPushButton::clicked, this, [this, visibleSlot]{ onBuyClicked(visibleSlot); });
        m_slotBtns.append(btn);
        slotsLayout->addWidget(btn);
    }
    mainLayout->addLayout(slotsLayout);

    //装备标题
    m_equipTitle = new QLabel(QString::fromUtf8("◇ 装备宝库"), this);
    m_equipTitle->setStyleSheet("color:#f0c060; background:transparent; border:0; font-size:12px; font-weight:bold;");
    mainLayout->addWidget(m_equipTitle);

    //装备按钮网格
    m_equipLayout = new QGridLayout();
    m_equipLayout->setSpacing(5);
    m_equipLayout->setColumnStretch(0, 1);
    m_equipLayout->setColumnStretch(1, 1);
    const QVector<EquipType> equipTypes = allEquipTypes();
    for (int i = 0; i < equipTypes.size(); ++i) {
        auto* btn = new QToolButton(this);
        btn->setFixedSize(68, 76);
        btn->setStyleSheet(kEquipCardStyle);
        btn->setEnabled(true);
        btn->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        btn->setIconSize(QSize(48, 48));
        btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        btn->setToolTip(QString::fromUtf8("点击查看装备功能；已获得装备可以拖到单位身上穿戴"));
        btn->installEventFilter(this);
        int displaySlot = i;
        connect(btn, &QToolButton::clicked, this, [this, displaySlot]{//装备点击逻辑
            if (displaySlot < 0 || displaySlot >= m_equipTypeByDisplay.size()) return;
            Equipment eq{m_equipTypeByDisplay[displaySlot]};
            const int poolIndex = (displaySlot < m_equipPoolIndexByDisplay.size()) ? m_equipPoolIndexByDisplay[displaySlot] : -1;
            m_equipInfoTitle->setText(eq.name());
            const bool canEquip = poolIndex >= 0 && m_game->phase() == GamePhase::Prep;
            m_equipInfoText->setText(eq.description() + QString::fromUtf8("\n")
                + (poolIndex >= 0
                    ? QString::fromUtf8("已获得：准备阶段可拖动到单位身上穿戴，也可点击单位完成穿戴。")
                    : QString::fromUtf8("未获得：击败敌人后有概率掉落。")));
            if (canEquip)
                m_game->setPendingEquip(poolIndex);
        });
        m_equipBtns.append(btn);
        m_equipLayout->addWidget(btn, i / 2, i % 2);
    }
    //装备滚动区
    auto* equipScroll = new QScrollArea(this);
    equipScroll->setWidgetResizable(true);
    equipScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    equipScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    equipScroll->setFrameShape(QFrame::NoFrame);
    equipScroll->setFixedHeight(164);
    equipScroll->setStyleSheet(R"(
        QScrollArea { background:transparent; border:0; }
        QScrollArea > QWidget > QWidget { background:transparent; }
        QScrollBar:vertical { background:#101426; width:8px; border-radius:4px; }
        QScrollBar::handle:vertical { background:#46527d; border-radius:4px; min-height:24px; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height:0; }
    )");
    auto* equipContent = new QWidget(equipScroll);
    equipContent->setStyleSheet("background:transparent; border:0;");
    auto* equipContentLayout = new QVBoxLayout(equipContent);
    equipContentLayout->setContentsMargins(0, 0, 2, 0);
    equipContentLayout->setSpacing(0);
    equipContentLayout->addLayout(m_equipLayout);
    equipContentLayout->addStretch();
    equipScroll->setWidget(equipContent);
    mainLayout->addWidget(equipScroll);

    //装备说明区
    auto* equipInfo = new QWidget(this);
    equipInfo->setFixedHeight(78);
    equipInfo->setStyleSheet(R"(
        QWidget { background:#171d31; border:1px solid #4b5688; border-radius:10px; }
        QLabel { background:transparent; border:0; }
    )");
    auto* equipInfoLayout = new QVBoxLayout(equipInfo);
    equipInfoLayout->setContentsMargins(8, 6, 8, 6);
    equipInfoLayout->setSpacing(3);
    m_equipInfoTitle = new QLabel(QString::fromUtf8("装备功能"), equipInfo);
    m_equipInfoTitle->setStyleSheet("color:#ffd47a; font-size:12px; font-weight:bold;");
    m_equipInfoText = new QLabel(QString::fromUtf8("点击装备查看效果；彩色装备可拖动到单位身上穿戴。"), equipInfo);
    m_equipInfoText->setWordWrap(true);
    m_equipInfoText->setStyleSheet("color:#d8e2ff; font-size:10px; line-height:135%;");
    equipInfoLayout->addWidget(m_equipInfoTitle);
    equipInfoLayout->addWidget(m_equipInfoText);
    mainLayout->addWidget(equipInfo);
    mainLayout->addStretch();

    // 信号连接
    connect(m_game, &Game::shopRefreshed,   this, &ShopWidget::refreshDisplay);
    connect(m_game, &Game::equipPoolChanged,this, &ShopWidget::refreshDisplay);
    connect(m_game, &Game::phaseChanged,    this, &ShopWidget::refreshDisplay);

    refreshDisplay();
}

//作用：判断点击槽位是否合法。一个可见槽位可能代表多个同类单位，购买第一个真实索引。调用 Game::buyUnit()。
void ShopWidget::onBuyClicked(int visibleSlot) {
    if (visibleSlot < 0 || visibleSlot >= m_visibleSlotGroups.size()) return;
    if (m_visibleSlotGroups[visibleSlot].isEmpty()) return;
    m_game->buyUnit(m_visibleSlotGroups[visibleSlot].first());
}

//作用：判断当前事件是否来自某个商店按钮。
bool ShopWidget::eventFilter(QObject* watched, QEvent* event) {
    int shopSlot = -1;
    for (int i = 0; i < m_slotBtns.size(); ++i) {
        if (watched == m_slotBtns[i]) { shopSlot = i; break; }
    }
    if (shopSlot >= 0) {
        if (event->type() == QEvent::Enter) {//鼠标进入，显示属性面板
            if (m_game && m_game->phase() == GamePhase::Prep
                && shopSlot < m_visibleSlotGroups.size()
                && !m_visibleSlotGroups[shopSlot].isEmpty()) {
                const QVector<Unit*>& shopUnits = m_game->shopUnits();
                const int unitIndex = m_visibleSlotGroups[shopSlot].first();
                if (unitIndex >= 0 && unitIndex < shopUnits.size())
                    m_game->hoverUnit(shopUnits[unitIndex]);
            }
        } else if (event->type() == QEvent::Leave) {//鼠标离开
            if (m_game) m_game->hoverUnit(nullptr);
        }
        return QWidget::eventFilter(watched, event);
    }

    int equipSlot = -1;//装备拖拽
    for (int i = 0; i < m_equipBtns.size(); ++i) {
        if (watched == m_equipBtns[i]) { equipSlot = i; break; }
    }
    if (equipSlot < 0) return QWidget::eventFilter(watched, event);

    if (event->type() == QEvent::MouseButtonPress) {
        auto* me = static_cast<QMouseEvent*>(event);
        if (me->button() == Qt::LeftButton)
            m_dragStartPos = me->pos();
    } else if (event->type() == QEvent::MouseMove) {
        auto* me = static_cast<QMouseEvent*>(event);
        if (!(me->buttons() & Qt::LeftButton)) return QWidget::eventFilter(watched, event);
        if ((me->pos() - m_dragStartPos).manhattanLength() < QApplication::startDragDistance())
            return QWidget::eventFilter(watched, event);
        const QVector<Equipment>& pool = m_game->equipPool();
        const int poolIndex = (equipSlot < m_equipPoolIndexByDisplay.size()) ? m_equipPoolIndexByDisplay[equipSlot] : -1;
        if (!m_game || m_game->phase() != GamePhase::Prep || poolIndex < 0 || poolIndex >= pool.size() || !pool[poolIndex].isValid()) return QWidget::eventFilter(watched, event);

        auto* drag = new QDrag(m_equipBtns[equipSlot]);
        auto* mime = new QMimeData();
        mime->setData("application/x-synera-equip", QByteArray::number(poolIndex));
        drag->setMimeData(mime);
        const QString path = assetPath(equipmentRelativePath(pool[poolIndex].type));
        if (!path.isEmpty())
            drag->setPixmap(QPixmap(path).scaled(42, 42, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        drag->exec(Qt::CopyAction);
        return true;
    }
    return QWidget::eventFilter(watched, event);
}

void ShopWidget::refreshDisplay() {
    //只有准备阶段允许购买等操作
    bool inPrep = (m_game->phase() == GamePhase::Prep);

    //商店单位聚合，将商店里的单位按类型分组
    m_visibleSlotGroups.clear();
    QMap<QString, int> typeToGroup;
    const QVector<Unit*>& shopUnits = m_game->shopUnits();
    //相同类型单位合并到一个可见按钮，显示“剩余 xN”
    for (int i = 0; i < shopUnits.size(); ++i) {
        Unit* u = shopUnits[i];
        if (!u) continue;
        const QString type = u->typeName();
        if (!typeToGroup.contains(type)) {
            typeToGroup[type] = m_visibleSlotGroups.size();
            m_visibleSlotGroups.append(QVector<int>{});
        }
        m_visibleSlotGroups[typeToGroup[type]].append(i);
    }

    //更新商店按钮
    for (int i = 0; i < m_slotBtns.size(); ++i) {
        auto* btn = m_slotBtns[i];
        if (i < m_visibleSlotGroups.size() && !m_visibleSlotGroups[i].isEmpty()) {
            Unit* u = shopUnits[m_visibleSlotGroups[i].first()];
            const int count = m_visibleSlotGroups[i].size();
            QString label = QString::fromUtf8("%1\n★ %2   %3💰\n剩余 x%4")//如果有对应单位显示单位名、星级、价格、剩余数量、头像
                .arg(u->displayName())
                .arg(u->starLevel())
                .arg(UNIT_COST)
                .arg(count);
            btn->show();
            btn->setText(label);
            const QString spritePath = assetPath(spriteRelativePathForType(u->typeName()));
            if (!spritePath.isEmpty()) {
                QPixmap pix(spritePath);
                btn->setIcon(QIcon(pix.scaled(68, 68, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
                btn->setIconSize(QSize(68, 68));
            } else {
                btn->setIcon(QIcon());
            }
            btn->setEnabled(inPrep);
            btn->setToolTip(QString::fromUtf8("点击购买 %1，当前商店剩余 %2 个").arg(u->displayName()).arg(count));
        } else {//如果没有单位隐藏空槽位
            btn->hide();
            btn->setIcon(QIcon());
            btn->setText("");
            btn->setEnabled(false);
            btn->setToolTip("");
        }
    }

    //装备池整理，获取当前拥有装备和完整装备目录
    const QVector<Equipment>& pool = m_game->equipPool();
    const QVector<EquipType> catalogTypes = allEquipTypes();

    //记录每种装备在装备池中第一个有效位置
    QMap<EquipType, int> firstPoolIndexByType;
    for (int poolIndex = 0; poolIndex < pool.size(); ++poolIndex) {
        if (!pool[poolIndex].isValid()) continue;
        if (!firstPoolIndexByType.contains(pool[poolIndex].type))
            firstPoolIndexByType[pool[poolIndex].type] = poolIndex;
    }

    //显示顺序：已拥有的装备排在前面，未拥有的装备排在后面
    QVector<EquipType> displayTypes;
    QVector<int> displayPoolIndexes;
    for (EquipType type : catalogTypes) {
        if (!firstPoolIndexByType.contains(type)) continue;
        displayTypes.append(type);
        displayPoolIndexes.append(firstPoolIndexByType[type]);
    }
    for (EquipType type : catalogTypes) {
        if (firstPoolIndexByType.contains(type)) continue;
        displayTypes.append(type);
        displayPoolIndexes.append(-1);
    }

    m_equipTypeByDisplay = displayTypes;
    m_equipPoolIndexByDisplay = displayPoolIndexes;

    for (int i = 0; i < m_equipBtns.size(); ++i) {
        auto* btn = m_equipBtns[i];
        if (i >= displayTypes.size()) {
            btn->hide();
            continue;
        }
        //更新装备按钮，生成当前显示槽位的装备信息
        const Equipment eq{displayTypes[i]};
        const int poolIndex = displayPoolIndexes[i];
        const bool owned = poolIndex >= 0;

        btn->show();
        //设置装备名，设置彩色或灰色图标，根据是否拥有设置样式设置装备名，设置彩色或灰色图标，根据是否拥有设置样式
        btn->setText(eq.name());
        btn->setIcon(equipmentIconForType(eq.type, owned));
        btn->setIconSize(QSize(48, 48));
        btn->setEnabled(true);
        btn->setStyleSheet(owned ? kEquipCardStyle : kEquipCardMissingStyle);
        btn->setToolTip(eq.name() + "\n" + eq.description() + QString::fromUtf8("\n")
            + (owned
                ? QString::fromUtf8("已获得：准备阶段可点击查看功能，或拖动到单位身上穿戴")
                : QString::fromUtf8("未获得：仅可预览功能")));
    }
}
