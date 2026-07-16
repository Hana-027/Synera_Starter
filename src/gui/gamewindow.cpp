#include "gui/gamewindow.h"
#include "core/constants.h"
#include "core/game.h"
#include "core/synergy.h"
#include "entity/unit.h"
#include <QTimer>
#include <QGraphicsProxyWidget>
#include <QGraphicsView>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QPainter>
#include <QFileDialog>
#include <QMessageBox>
#include <QSplitter>
#include <QApplication>
#include <QCoreApplication>
#include <QFileInfo>
#include <QDir>
#include <QFrame>
#include <QPixmap>
#include <QDialog>
#include <QScrollArea>
#include <QGridLayout>
#include <QListWidget>
#include <QLineEdit>
#include <QDialogButtonBox>
#include <QRegularExpression>
#include <QLineEdit>
#include <QSpinBox>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QGraphicsDropShadowEffect>
#include <QScreen>
#include <QtGlobal>

static QString saveDirPath() {
    const QString dir = QCoreApplication::applicationDirPath() + "/saves";
    QDir().mkpath(dir);
    return dir;
}

static QString normalizedSaveFileName(QString name) {
    name = name.trimmed();
    if (name.isEmpty())
        name = QStringLiteral("synera_save");
    name = QFileInfo(name).fileName();
    static const QRegularExpression invalidChars(QStringLiteral("[\\\\/:*?\"<>|]"));
    name.replace(invalidChars, QStringLiteral("_"));
    if (!name.endsWith(QStringLiteral(".json"), Qt::CaseInsensitive))
        name += QStringLiteral(".json");
    return name;
}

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

//根据单位类型返回默认图片路径，用于开始页/规则页显示单位头像
static QString spriteRelativePathForType(const QString& type) {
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

//普通按钮样式，使用蓝紫风格
static const QString kButtonStyle =
    "QPushButton { background:qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #29314f, stop:1 #161a2e);"
    " color:#edf2ff; border:1px solid #6574c8; border-radius:9px; padding:6px 10px;"
    " font-size:12px; font-weight:600; }"
    "QPushButton:hover { background:qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #39457a, stop:1 #222847); border-color:#9aa8ff; }"
    "QPushButton:pressed { background:#121526; border-color:#f0c060; }"
    "QPushButton:disabled { background:#1b1d29; color:#60677e; border-color:#30364a; }";

//战斗/确认类按钮样式，使用金色风格
static const QString kCombatBtnStyle =
    "QPushButton { background:qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #d9a441, stop:0.48 #9a6123, stop:1 #4b2d18);"
    " color:#fff5d6; border:1px solid #ffd27a; border-radius:10px; padding:7px 12px;"
    " font-size:13px; font-weight:bold; }"
    "QPushButton:hover { background:qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #f0bd5c, stop:1 #70411d); }"
    "QPushButton:pressed { background:#3b2417; }"
    "QPushButton:disabled { background:#24232c; color:#6a6570; border-color:#3a3844; }";

//自定义开始页/加载页背景    
class StartBackgroundPage : public QWidget {
public:
    using QWidget::QWidget;

protected:
    //每次页面重绘时绘制背景
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

        QRadialGradient base(width() * 0.50, height() * 0.38, qMax(width(), height()) * 0.82);
        base.setColorAt(0.0, QColor(51, 59, 104));
        base.setColorAt(0.45, QColor(20, 24, 45));
        base.setColorAt(1.0, QColor(7, 9, 18));
        painter.fillRect(rect(), base);

        const qreal radius = 88.0;
        const qreal colSpacing = radius * qSqrt(3.0);
        const qreal rowSpacing = radius * 1.5;
        const QPointF origin(-colSpacing, height() * 0.12);
        painter.setPen(QPen(QColor(150, 170, 255, 20), 2));
        painter.setBrush(QColor(35, 48, 88, 36));
        const int rows = qCeil(height() / rowSpacing) + 3;
        const int cols = qCeil(width() / colSpacing) + 3;
        for (int row = 0; row < rows; ++row) {
            for (int col = 0; col < cols; ++col) {
                const qreal xOffset = (row % 2 == 0) ? colSpacing * 0.5 : 0.0;
                const QPointF center(origin.x() + xOffset + col * colSpacing, origin.y() + row * rowSpacing);
                QPolygonF hex;
                for (int i = 0; i < 6; ++i) {
                    const qreal a = qDegreesToRadians(60.0 * i - 90.0);
                    hex.append(QPointF(center.x() + radius * qCos(a), center.y() + radius * qSin(a)));
                }
                painter.drawPolygon(hex);
            }
        }

        const QPixmap fighter(assetPath("assets/craftpix-reaper-man-chibi-2d-game-sprites/Reaper_Man_1/PNG/PNG Sequences/Slashing in The Air/0_Reaper_Man_Slashing in The Air_005.png"));
        const QPixmap knight(assetPath("assets/craftpix-satyr-tiny-style-2d-sprites/PNG/Satyr_03/PNG Sequences/Idle/Satyr_03_Idle_000.png"));
        const QPixmap assassin(assetPath("assets/craftpix-reaper-man-chibi-2d-game-sprites/Reaper_Man_3/PNG/PNG Sequences/Idle/0_Reaper_Man_Idle_000.png"));
        const QPixmap ranger(assetPath("assets/craftpix-satyr-tiny-style-2d-sprites/PNG/Satyr_01/PNG Sequences/Attacking/Satyr_01_Attacking_010.png"));
        const QPixmap mage(assetPath("assets/craftpix-reaper-man-chibi-2d-game-sprites/Reaper_Man_2/PNG/PNG Sequences/Idle/0_Reaper_Man_Idle_000.png"));
        const QPixmap priest(assetPath("assets/craftpix-satyr-tiny-style-2d-sprites/PNG/Satyr_02/PNG Sequences/Idle/Satyr_02_Idle_000.png"));
        const QRectF fighterRect(width() * -0.14, height() * -0.03, width() * 0.67, height() * 1.04);
        const QRectF rangerRect(width() * 0.50, height() * -0.07, width() * 0.70, height() * 1.10);
        drawSoftSprite(painter, fighter, fighterRect, false);
        drawSoftSprite(painter, ranger, rangerRect, true);

        QLinearGradient shade(0, 0, width(), height());
        shade.setColorAt(0.0, QColor(5, 7, 14, 96));
        shade.setColorAt(0.48, QColor(8, 10, 22, 56));
        shade.setColorAt(1.0, QColor(5, 7, 14, 142));
        painter.fillRect(rect(), shade);
    }

private:
    //把角色图绘制成柔和、带残影的大背景图
    static void drawSoftSprite(QPainter& painter, const QPixmap& pixmap, const QRectF& target, bool mirrored, const QPainterPath& occlusion = {}) {
        if (pixmap.isNull()) return;
        const QPointF offsets[] = {
            QPointF(-12, -8), QPointF(12, -7), QPointF(-10, 9), QPointF(10, 8), QPointF(0, 0)
        };
        for (const QPointF& offset : offsets) {
            painter.save();
            if (!occlusion.isEmpty()) {
                QPainterPath visibleArea;
                visibleArea.addRect(painter.viewport());
                painter.setClipPath(visibleArea.subtracted(occlusion));
            }
            painter.setOpacity(offset.isNull() ? 0.38 : 0.13);
            QRectF r = target.translated(offset).adjusted(-36, -36, 36, 36);
            if (mirrored) {
                painter.translate(r.x() + r.width(), r.y());
                painter.scale(-1, 1);
                painter.drawPixmap(QRectF(0, 0, r.width(), r.height()), pixmap, pixmap.rect());
            } else {
                painter.drawPixmap(r, pixmap, pixmap.rect());
            }
            painter.restore();
        }
    }
};

//构造函数，创建主窗口和游戏核心对象
GameWindow::GameWindow(QWidget* parent)
    : QMainWindow(parent)
    , m_game(new Game(this))
{
    setWindowTitle(QString::fromUtf8("Synera: Synergy Auto-Arena"));
    //窗口尺寸
    const QRect available = screen() ? screen()->availableGeometry() : QApplication::primaryScreen()->availableGeometry();
    const int targetWidth = qMin(1680, qMax(1280, available.width() - 12));
    const int targetHeight = qMin(820, qMax(680, available.height() - 36));
    setFixedSize(targetWidth, targetHeight);
    applyStyleSheet();//初始化
    setupUI();
    //单位 hover 延迟，作用：鼠标停在单位上 2 秒后显示属性弹窗
    m_unitHoverTimer = new QTimer(this);
    m_unitHoverTimer->setSingleShot(true);
    connect(m_unitHoverTimer, &QTimer::timeout, this, [this]{
        showUnitPanelNow(m_hoverUnit);
    });
    m_game->initialize();//游戏初始化，初始化游戏逻辑、棋盘、商店等
}

GameWindow::~GameWindow() = default;

/*设置全局样式，包括：
主窗口背景
普通 QWidget 文字颜色和字体
分割条
QGraphicsView
滚动条
Tooltip*/
void GameWindow::applyStyleSheet() {
    setStyleSheet(R"(
        QMainWindow, QWidget {
            background-color: #0f1220;
            color: #dce5ff;
            font-family: "Microsoft YaHei", "Segoe UI", sans-serif;
        }
        QSplitter::handle { background: #252b46; }
        QGraphicsView {
            background: #090b14;
            border: 1px solid #303a66;
            border-radius: 14px;
        }
        QScrollBar { background: #101426; border: 0; }
        QScrollBar::handle { background: #46527d; border-radius: 4px; }
        QLabel { color: #dce5ff; }
        QToolTip {
            background: #11182b;
            color: #f4e7c0;
            border: 1px solid #b68b3c;
            padding: 6px;
        }
    )");
}

void GameWindow::setupUI() {
    //使用页面栈作为主窗口中心
    m_pages = new QStackedWidget(this);
    setCentralWidget(m_pages);

    //创建三个页面
    m_startPage = createStartPage();
    m_loadingPage = createLoadingPage();
    m_gamePage = createGamePage();
    //默认显示开始页
    m_pages->addWidget(m_startPage);
    m_pages->addWidget(m_loadingPage);
    m_pages->addWidget(m_gamePage);
    m_pages->setCurrentWidget(m_startPage);
}

//创建开始菜单页
/*主要结构：

StartBackgroundPage 背景。
中间 menuStack。
半透明 copyPanel 菜单面板。
大标题 Synera 自走棋。
描述文本。*/
QWidget* GameWindow::createStartPage() {
    auto* page = new StartBackgroundPage(this);
    page->setObjectName("startPage");
    page->setStyleSheet(R"(
        QWidget#startPage {
            background:transparent;
        }
    )");

    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(90, 56, 90, 56);
    layout->setSpacing(18);

    auto* heroRow = new QHBoxLayout();
    heroRow->setSpacing(36);

    auto* menuStack = new QWidget(page);
    menuStack->setFixedSize(620, 360);
    menuStack->setStyleSheet("background:transparent; border:0;");

    auto* copyPanel = new QFrame(menuStack);
    copyPanel->setGeometry(100, 82, 420, 260);
    copyPanel->setStyleSheet(R"(
        QFrame {
            background:rgba(13, 18, 34, 214);
            border:1px solid #3f4b84;
            border-radius:24px;
        }
    )");
    auto* copyLayout = new QVBoxLayout(copyPanel);
    copyLayout->setContentsMargins(30, 58, 30, 30);
    copyLayout->setSpacing(16);
    copyLayout->setAlignment(Qt::AlignCenter);

    auto* title = new QLabel(QString::fromUtf8("Synera 自走棋"), menuStack);
    title->setGeometry(0, 12, 620, 118);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("color:#ffcf55; font-family:'Microsoft YaHei UI Black','Microsoft YaHei','SimHei'; font-size:68px; font-weight:1000; letter-spacing:0px; border:0; background:transparent;");
    auto* titleShadow = new QGraphicsDropShadowEffect(title);
    titleShadow->setBlurRadius(14);
    titleShadow->setOffset(0, 5);
    titleShadow->setColor(QColor(0, 0, 0, 230));
    title->setGraphicsEffect(titleShadow);
    title->raise();

    auto* desc = new QLabel(QString::fromUtf8("暗影竞技场已开启，组合羁绊，守住最后一轮"), copyPanel);
    desc->setAlignment(Qt::AlignCenter);
    desc->setWordWrap(false);
    desc->setStyleSheet("color:#c9d2ec; font-size:12px; border:0; background:transparent;");
    copyLayout->addWidget(desc);

    auto* startBtn = new QPushButton(QString::fromUtf8("开始游戏"), copyPanel);
    startBtn->setStyleSheet(kCombatBtnStyle);
    startBtn->setFixedSize(240, 42);
    copyLayout->addWidget(startBtn, 0, Qt::AlignCenter);

    auto* loadBtn = new QPushButton(QString::fromUtf8("读取存档"), copyPanel);
    loadBtn->setStyleSheet(kButtonStyle);
    loadBtn->setFixedSize(240, 42);
    copyLayout->addWidget(loadBtn, 0, Qt::AlignCenter);

    auto* exitBtn = new QPushButton(QString::fromUtf8("退出游戏"), copyPanel);
    exitBtn->setStyleSheet(kButtonStyle);
    exitBtn->setFixedSize(240, 42);
    copyLayout->addWidget(exitBtn, 0, Qt::AlignCenter);

    heroRow->addStretch();
    heroRow->addWidget(menuStack);
    heroRow->addStretch();

    layout->addStretch();
    layout->addLayout(heroRow);
    layout->addStretch();

    //按钮连接
    connect(startBtn, &QPushButton::clicked, this, &GameWindow::onStartNewGame);
    connect(loadBtn, &QPushButton::clicked, this, &GameWindow::onLoadGame);
    connect(exitBtn, &QPushButton::clicked, qApp, &QApplication::quit);
    return page;
}

//创建加载页
QWidget* GameWindow::createLoadingPage() {
    auto* page = new StartBackgroundPage(this);
    page->setObjectName("loadingPage");
    page->setStyleSheet("QWidget#loadingPage { background:transparent; }");

    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(90, 70, 90, 70);
    layout->addStretch();

    m_loadingText = new QLabel(QString::fromUtf8("正在进入暗影竞技场... 0%"), page);
    m_loadingText->setAlignment(Qt::AlignCenter);
    m_loadingText->setStyleSheet("color:#ffdb7a; font-size:18px; font-weight:800; background:transparent; border:0;");
    layout->addWidget(m_loadingText);

    auto* barWrap = new QWidget(page);
    barWrap->setFixedSize(1000, 110);
    barWrap->setStyleSheet("background:transparent; border:0;");

    m_loadingBar = new QProgressBar(barWrap);
    m_loadingBar->setRange(0, 100);
    m_loadingBar->setValue(0);
    m_loadingBar->setTextVisible(false);
    m_loadingBar->setGeometry(120, 60, 760, 24);
    m_loadingBar->setStyleSheet(R"(
        QProgressBar {
            background:rgba(7, 10, 20, 210);
            border:1px solid #ffe08a;
            border-radius:11px;
        }
        QProgressBar::chunk {
            background:qlineargradient(x1:0,y1:0,x2:1,y2:0, stop:0 #6d4117, stop:0.45 #e4a93f, stop:1 #fff0a8);
            border-radius:10px;
        }
    )");

    m_loadingFighter = new QLabel(barWrap);
    m_loadingFighter->setFixedSize(64, 64);
    m_loadingFighter->setStyleSheet("background:transparent; border:0;");
    m_loadingFighter->setAlignment(Qt::AlignCenter);
    QPixmap fighter(assetPath("assets/craftpix-reaper-man-chibi-2d-game-sprites/Reaper_Man_1/PNG/PNG Sequences/Running/0_Reaper_Man_Running_005.png"));
    if (fighter.isNull())
        fighter.load(assetPath("assets/craftpix-reaper-man-chibi-2d-game-sprites/Reaper_Man_1/PNG/PNG Sequences/Slashing in The Air/0_Reaper_Man_Slashing in The Air_005.png"));
    if (fighter.isNull())
        fighter.load(assetPath("assets/craftpix-reaper-man-chibi-2d-game-sprites/Reaper_Man_1/PNG/PNG Sequences/Idle/0_Reaper_Man_Idle_000.png"));
    if (!fighter.isNull())
        m_loadingFighter->setPixmap(fighter.scaled(58, 58, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    else
        m_loadingFighter->setText(QString::fromUtf8("⚔"));

    layout->addWidget(barWrap, 0, Qt::AlignHCenter);
    layout->addSpacing(22);

    m_loadingTimer = new QTimer(this);
    connect(m_loadingTimer, &QTimer::timeout, this, &GameWindow::advanceLoading);
    return page;
}

//创建真正游戏界面
QWidget* GameWindow::createGamePage() {
    auto* page = new QWidget(this);
    auto* rootLayout = new QVBoxLayout(page);
    rootLayout->setSpacing(0);
    rootLayout->setContentsMargins(0, 0, 0, 0);

    auto* mainSplit = new QSplitter(Qt::Horizontal, page);//使用横向分割器

    //左侧商店
    m_shop = new ShopWidget(m_game, mainSplit);

    //中间棋盘视图
    m_view = new QGraphicsView(mainSplit);
    m_view->setRenderHint(QPainter::Antialiasing, true);
    m_view->setDragMode(QGraphicsView::NoDrag);
    m_view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_view->setMouseTracking(true);
    m_view->viewport()->setMouseTracking(true);
    m_view->setBackgroundBrush(QColor(18, 18, 28));
    m_view->setMinimumSize(760, 420);

    auto* sidebar = new QWidget(mainSplit);
    sidebar->setObjectName("gameSidebar");
    sidebar->setStyleSheet(R"(
        QWidget#gameSidebar {
            background:qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #161b32, stop:1 #0f1325);
            border-left:1px solid #303a66;
        }
    )");
    sidebar->setMinimumWidth(245);
    sidebar->setMaximumWidth(275);
    auto* sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setSpacing(4);
    sideLayout->setContentsMargins(0, 0, 0, 0);

    //右侧栏
    m_hud     = new HudWidget(m_game, sidebar);
    m_synergy = new SynergyWidget(m_game, sidebar);
    sideLayout->addWidget(m_hud);
    sideLayout->addWidget(m_synergy);

    auto* unitPanel = new QWidget(sidebar);
    unitPanel->setStyleSheet(R"(
        QWidget {
            background:qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #242b4a, stop:1 #171c31);
            border:1px solid #4b5688;
            border-radius:12px;
        }
    )");
    //单位属性面板
    auto* unitPanelLayout = new QVBoxLayout(unitPanel);
    unitPanelLayout->setContentsMargins(8, 8, 8, 8);
    unitPanelLayout->setSpacing(5);
    m_unitPanelTitle = new QLabel(QString::fromUtf8("单位属性"), unitPanel);
    m_unitPanelTitle->setStyleSheet("color:#ffd47a; font-size:14px; font-weight:bold; border:0; background:transparent;");
    m_unitPanelStats = new QLabel(QString::fromUtf8("将鼠标在单位上停留 2 秒，属性会显示在这里或单位旁边。"), unitPanel);
    m_unitPanelStats->setWordWrap(true);
    m_unitPanelStats->setStyleSheet("color:#d8e2ff; font-size:11px; line-height:140%; border:0; background:transparent;");
    unitPanelLayout->addWidget(m_unitPanelTitle);
    unitPanelLayout->addWidget(m_unitPanelStats);
    sideLayout->addWidget(unitPanel);

    auto* btnGroup = new QWidget(sidebar);
    auto* btnLayout = new QVBoxLayout(btnGroup);
    btnLayout->setSpacing(5);
    btnLayout->setContentsMargins(10, 4, 10, 4);

    //按钮
    m_combatBtn = new QPushButton(QString::fromUtf8("▶ 开始战斗"), btnGroup);
    m_combatBtn->setStyleSheet(kCombatBtnStyle);
    btnLayout->addWidget(m_combatBtn);

    m_saveBtn = new QPushButton(QString::fromUtf8("💾 存档"), btnGroup);
    m_saveBtn->setStyleSheet(kButtonStyle);
    btnLayout->addWidget(m_saveBtn);

    m_loadBtn = new QPushButton(QString::fromUtf8("📂 读档"), btnGroup);
    m_loadBtn->setStyleSheet(kButtonStyle);
    btnLayout->addWidget(m_loadBtn);

    m_resetBtn = new QPushButton(QString::fromUtf8("↺ 重置游戏"), btnGroup);
    m_resetBtn->setStyleSheet(kButtonStyle);
    btnLayout->addWidget(m_resetBtn);

    m_rulesBtn = new QPushButton(QString::fromUtf8("📜 游戏规则"), btnGroup);
    m_rulesBtn->setStyleSheet(kButtonStyle);
    btnLayout->addWidget(m_rulesBtn);

    m_lanBtn = new QPushButton(QString::fromUtf8("🌐 创建/加入联机"), btnGroup);
    m_lanBtn->setStyleSheet(kButtonStyle);
    btnLayout->addWidget(m_lanBtn);

    m_lanReadyBtn = new QPushButton(QString::fromUtf8("✅ 准备 PvP"), btnGroup);
    m_lanReadyBtn->setStyleSheet(kCombatBtnStyle);
    btnLayout->addWidget(m_lanReadyBtn);

    sideLayout->addWidget(btnGroup);
    sideLayout->addStretch();

    mainSplit->addWidget(m_shop);
    mainSplit->addWidget(m_view);
    mainSplit->addWidget(sidebar);
    mainSplit->setStretchFactor(0, 0);
    mainSplit->setStretchFactor(1, 1);
    mainSplit->setStretchFactor(2, 0);
    mainSplit->setCollapsible(0, false);
    mainSplit->setCollapsible(1, false);
    mainSplit->setCollapsible(2, false);
    mainSplit->setSizes({180, 1180, 210});

    rootLayout->addWidget(mainSplit, 1);

    //状态栏
    m_statusLabel = new QLabel(QString::fromUtf8("准备就绪"), page);
    m_statusLabel->setStyleSheet(
        "background:#0b0f1d; color:#9ff0b5; padding:4px 10px; font-size:12px; font-weight:600;"
        " border-top:1px solid #303a66;");
    m_statusLabel->setFixedHeight(28);
    rootLayout->addWidget(m_statusLabel);

    m_view->setScene(m_game->scene());

    //信号连接
    connect(m_combatBtn, &QPushButton::clicked, this, &GameWindow::onStartCombat);
    connect(m_saveBtn,   &QPushButton::clicked, this, &GameWindow::onSaveGame);
    connect(m_loadBtn,   &QPushButton::clicked, this, &GameWindow::onLoadGame);
    connect(m_resetBtn,  &QPushButton::clicked, this, &GameWindow::onResetGame);
    connect(m_rulesBtn,  &QPushButton::clicked, this, &GameWindow::showRulesDialog);
    connect(m_lanBtn,    &QPushButton::clicked, this, &GameWindow::showLanDialog);
    connect(m_lanReadyBtn, &QPushButton::clicked, this, &GameWindow::onLanReadyClicked);

    connect(m_game, &Game::networkStatusChanged, this, [this](const QString& status){
        if (m_statusLabel) m_statusLabel->setText(status);
    });
    connect(m_game, &Game::lanReadyChanged, this, [this](bool localReady, bool remoteReady){
        if (!m_lanReadyBtn) return;
        m_lanReadyBtn->setText(localReady
            ? QString::fromUtf8("⏳ 已准备，等待对方")
            : QString::fromUtf8("✅ 准备 PvP"));
        m_lanReadyBtn->setToolTip(QString::fromUtf8("本机：%1\n对方：%2")
            .arg(localReady ? QString::fromUtf8("已准备") : QString::fromUtf8("未准备"))
            .arg(remoteReady ? QString::fromUtf8("已准备") : QString::fromUtf8("未准备")));
    });

    connect(m_game, &Game::gameOver,      this, &GameWindow::onGameOver);
    connect(m_game, &Game::roundResolved, this, &GameWindow::showRoundResult);
    connect(m_game, &Game::phaseChanged,  this, &GameWindow::onPhaseChanged);
    connect(m_game, &Game::unitHovered,   this, &GameWindow::updateUnitPanel);
    connect(m_game, &Game::message, this, [this](const QString& msg){
        m_statusLabel->setText(msg);
    });

    QTimer::singleShot(100, this, &GameWindow::fitBoardView);
    return page;
}

//加载页控制
void GameWindow::showLoadingPage() {
    m_pages->setCurrentWidget(m_loadingPage);
    updateLoadingFighterPos();
}

void GameWindow::advanceLoading() {
    m_loadingProgress = qMin(100, m_loadingProgress + 3 + (m_loadingProgress / 24));
    if (m_loadingBar) m_loadingBar->setValue(m_loadingProgress);
    if (m_loadingText)
        m_loadingText->setText(QString::fromUtf8("正在进入暗影竞技场... %1%").arg(m_loadingProgress));
    updateLoadingFighterPos();
    if (m_loadingProgress >= 100)
        finishStartLoading();
}

void GameWindow::finishStartLoading() {
    if (m_loadingTimer) m_loadingTimer->stop();
    m_combatBtn->setEnabled(true);
    m_statusLabel->setText(QString::fromUtf8("新游戏开始，请布置阵容。"));
    showGamePage();
    QTimer::singleShot(180, this, &GameWindow::showRulesDialog);
}

void GameWindow::updateLoadingFighterPos() {
    if (!m_loadingBar || !m_loadingFighter) return;
    const QRect r = m_loadingBar->geometry();
    const qreal ratio = qBound(0.0, m_loadingProgress / 100.0, 1.0);
    const int x = r.x() + static_cast<int>(r.width() * ratio) - m_loadingFighter->width() / 2;
    const int y = r.y() - 48;
    m_loadingFighter->move(qBound(r.x() - 20, x, r.x() + r.width() - 24), y);
    m_loadingFighter->raise();
}

//切换到游戏页
void GameWindow::showGamePage() {
    m_pages->setCurrentWidget(m_gamePage);
    fitBoardView();
}

//适配棋盘视图
void GameWindow::fitBoardView() {
    if (m_view && m_game && m_game->scene())
        m_view->fitInView(m_game->scene()->sceneRect(), Qt::KeepAspectRatio);
}

//显示游戏规则弹窗
void GameWindow::showLanDialog() {
    QDialog dialog(this);
    dialog.setWindowTitle(QString::fromUtf8("局域网联机"));
    dialog.setModal(true);
    dialog.resize(430, 230);
    dialog.setStyleSheet(R"(
        QDialog { background:#12182b; color:#dce5ff; font-family:"Microsoft YaHei", "Segoe UI", sans-serif; }
        QLabel { background:transparent; border:0; color:#dce5ff; }
        QLineEdit, QSpinBox { background:#0b1020; color:#edf2ff; border:1px solid #6574c8; border-radius:7px; padding:6px; }
    )");

    auto* layout = new QVBoxLayout(&dialog);
    auto* info = new QLabel(QString::fromUtf8("同一局域网内，一台电脑点击“创建房间”，另一台输入主机 IP 后点击“加入房间”。\n双方布阵后点击“准备 PvP”，即可用双方阵容进行对战。"), &dialog);
    info->setWordWrap(true);
    layout->addWidget(info);

    auto* form = new QFormLayout();
    auto* ipEdit = new QLineEdit(QStringLiteral("127.0.0.1"), &dialog);
    auto* portSpin = new QSpinBox(&dialog);
    portSpin->setRange(1024, 65535);
    portSpin->setValue(45454);
    form->addRow(QString::fromUtf8("主机 IP："), ipEdit);
    form->addRow(QString::fromUtf8("端口："), portSpin);
    layout->addLayout(form);

    auto* row = new QHBoxLayout();
    auto* hostBtn = new QPushButton(QString::fromUtf8("创建房间"), &dialog);
    auto* joinBtn = new QPushButton(QString::fromUtf8("加入房间"), &dialog);
    auto* leaveBtn = new QPushButton(QString::fromUtf8("退出联机"), &dialog);
    hostBtn->setStyleSheet(kCombatBtnStyle);
    joinBtn->setStyleSheet(kButtonStyle);
    leaveBtn->setStyleSheet(kButtonStyle);
    row->addWidget(hostBtn);
    row->addWidget(joinBtn);
    row->addWidget(leaveBtn);
    layout->addLayout(row);

    connect(hostBtn, &QPushButton::clicked, &dialog, [this, portSpin, &dialog]{
        if (m_game->startLanHost(static_cast<quint16>(portSpin->value())))
            dialog.accept();
    });
    connect(joinBtn, &QPushButton::clicked, &dialog, [this, ipEdit, portSpin, &dialog]{
        m_game->joinLanGame(ipEdit->text().trimmed(), static_cast<quint16>(portSpin->value()));
        dialog.accept();
    });
    connect(leaveBtn, &QPushButton::clicked, &dialog, [this, &dialog]{
        m_game->leaveLanGame();
        dialog.accept();
    });

    dialog.exec();
}

void GameWindow::onLanReadyClicked() {
    const bool nextReady = !m_game->localLanReady();
    m_game->setLanReady(nextReady);
}

void GameWindow::showRulesDialog() {
    QDialog dialog(this);
    dialog.setWindowTitle(QString::fromUtf8("游戏规则"));
    dialog.setModal(true);
    dialog.resize(820, 700);
    dialog.setStyleSheet(R"(
        QDialog {
            background:qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #1b2240, stop:1 #0d1224);
            color:#dce5ff;
            font-family:"Microsoft YaHei", "Segoe UI", sans-serif;
        }
        QFrame#rulesCard {
            background:rgba(14, 20, 39, 205);
            border:1px solid #4b5688;
            border-radius:14px;
        }
        QLabel#rulesTitle {
            color:#ffd47a;
            font-size:26px;
            font-weight:900;
            background:transparent;
            border:0;
        }
        QLabel#sectionTitle {
            color:#95f0ff;
            font-size:15px;
            font-weight:bold;
            background:transparent;
            border:0;
        }
        QLabel#sectionText {
            color:#d8e2ff;
            font-size:12px;
            line-height:145%;
            background:transparent;
            border:0;
        }
        QScrollArea {
            background:transparent;
            border:0;
        }
        QScrollArea > QWidget > QWidget {
            background:transparent;
        }
        QScrollBar:vertical {
            background:#101426;
            width:10px;
            border-radius:5px;
        }
        QScrollBar::handle:vertical {
            background:#6574c8;
            border-radius:5px;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height:0;
        }
    )");

    auto* rootLayout = new QVBoxLayout(&dialog);
    rootLayout->setContentsMargins(18, 18, 18, 18);
    rootLayout->setSpacing(12);

    auto* title = new QLabel(QString::fromUtf8("✦ Synera 游戏规则 ✦"), &dialog);
    title->setObjectName("rulesTitle");
    title->setAlignment(Qt::AlignCenter);
    rootLayout->addWidget(title);

    auto* scroll = new QScrollArea(&dialog);
    scroll->setWidgetResizable(true);
    auto* content = new QWidget(scroll);
    auto* contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(4, 4, 4, 4);
    contentLayout->setSpacing(10);

    auto addCard = [&](const QString& heading, const QString& body) {
        auto* card = new QFrame(content);
        card->setObjectName("rulesCard");
        auto* layout = new QVBoxLayout(card);
        layout->setContentsMargins(14, 12, 14, 12);
        layout->setSpacing(6);

        auto* h = new QLabel(heading, card);
        h->setObjectName("sectionTitle");
        layout->addWidget(h);

        auto* text = new QLabel(body, card);
        text->setObjectName("sectionText");
        text->setWordWrap(true);
        layout->addWidget(text);
        contentLayout->addWidget(card);
        return card;
    };

    addCard(QString::fromUtf8("游戏目标"), QString::fromUtf8(
        "在最多 %1 轮比赛中经营阵容、击败敌方。战斗胜利会增加胜场，失败会扣除生命；生命归零或达到最大轮数后进入最终结算。")
        .arg(MAX_MATCH_ROUNDS));

    addCard(QString::fromUtf8("回合流程"), QString::fromUtf8(
        "准备阶段：购买英雄、刷新商店、升级人口、拖拽布阵、分配装备。\n"
        "战斗阶段：双方单位自动移动、攻击、积攒法力并释放技能。\n"
        "结算阶段：根据胜负更新比分、生命和金币，然后进入下一轮准备。"));

    addCard(QString::fromUtf8("棋盘与备战区"), QString::fromUtf8(
        "棋盘为 %1×%2，己方可在玩家半场布阵；备战区可暂存最多 %3 名单位。\n"
        "拖拽单位到己方棋盘可上阵，人口不足时不能放入更多单位；拖回备战区可调整阵容。")
        .arg(BOARD_ROWS).arg(BOARD_COLS).arg(BENCH_SIZE));

    addCard(QString::fromUtf8("单位属性"), QString::fromUtf8(
        "每个单位都有基础属性：生命值 HP、攻击力 ATK、攻击距离 Range、最大法力 Max Mana 和当前法力 Mana。\n"
        "攻击距离按六边形棋盘格计算；单位攻击会获得法力，法力达到上限后自动释放技能。"));

    addCard(QString::fromUtf8("扩展属性"), QString::fromUtf8(
        "星阶会提高生命和攻击等基础属性；装备会影响攻击、生命、攻速、法力和吸血。\n"
        "控制归属用于判断敌我；羁绊用于统计组合加成；阵营是单位的背景分类属性。\n"
        "状态/Buff 包括护盾、眩晕、回血、连击、暴击、吸血和技能伤害倍率等。"));

    addCard(QString::fromUtf8("商店、经济与人口"), QString::fromUtf8(
        "初始金币：%1。购买单位：%2 金币；刷新商店：%3 金币；升级人口：%4 金币。\n"
        "胜利奖励：%5 金币；失败补偿：%6 金币；每轮还有 %7 金币基础奖励。\n"
        "每 %8 金币提供 1 点利息，最多 %9 点。初始人口 %10，最高人口 %11。")
        .arg(INIT_GOLD).arg(UNIT_COST).arg(REFRESH_COST).arg(LEVEL_UP_COST)
        .arg(GOLD_WIN).arg(GOLD_LOSE).arg(ROUND_BONUS)
        .arg(INTEREST_DIV).arg(INTEREST_MAX).arg(INIT_POP_CAP).arg(MAX_POP_CAP));

    addCard(QString::fromUtf8("升星与装备"), QString::fromUtf8(
        "%1 个同名同星单位会自动合成为更高星级，最高 %2 星。高星单位会获得明显更高的生命、攻击、攻速和回蓝速度，体型也会变大。\n"
        "合成会减少单位数量，但保留的高星单位单体战斗力会大幅增强；击败敌人后有概率掉落基础装备，装备会出现在装备宝库中，点击装备后再点击己方棋盘或备战区单位即可穿戴。")
        .arg(MERGE_COUNT).arg(MAX_STAR));

    addCard(QString::fromUtf8("法力与技能"), QString::fromUtf8(
        "单位每次攻击获得 %1 点法力。法力达到上限后自动释放技能，释放后法力归零。\n"
        "高伤害、控制、治疗、护盾和突进技能都会围绕法力节奏触发。")
        .arg(MANA_PER_ATTACK));

    QString synergyText;
    for (const SynergyEffect& eff : Synergy::allEffects()) {
        synergyText += QString::fromUtf8("◆ %1：需要 %2 名，%3\n")
            .arg(eff.name)
            .arg(eff.threshold)
            .arg(eff.description);
    }
    addCard(QString::fromUtf8("羁绊效果"), synergyText.trimmed());

    auto* unitsCard = new QFrame(content);
    unitsCard->setObjectName("rulesCard");
    auto* unitsLayout = new QVBoxLayout(unitsCard);
    unitsLayout->setContentsMargins(14, 12, 14, 12);
    unitsLayout->setSpacing(8);
    auto* unitsTitle = new QLabel(QString::fromUtf8("单位功能与图案"), unitsCard);
    unitsTitle->setObjectName("sectionTitle");
    unitsLayout->addWidget(unitsTitle);

    auto addUnit = [&](const QString& type, const QString& name, const QString& camp, const QString& role,
                       const QString& skill, const QString& description) {
        auto* row = new QFrame(unitsCard);
        row->setStyleSheet("QFrame { background:#12182d; border:1px solid #303a66; border-radius:10px; }");
        auto* rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(8, 7, 8, 7);
        rowLayout->setSpacing(10);

        auto* icon = new QLabel(row);
        icon->setFixedSize(58, 58);
        icon->setAlignment(Qt::AlignCenter);
        icon->setStyleSheet("background:#0b1020; border:1px solid #6574c8; border-radius:10px; color:#ffd47a; font-size:22px;");
        QPixmap pix(assetPath(spriteRelativePathForType(type)));
        if (!pix.isNull())
            icon->setPixmap(pix.scaled(50, 50, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        else
            icon->setText(QString::fromUtf8("✦"));
        rowLayout->addWidget(icon);

        auto* info = new QLabel(QString::fromUtf8(
            "<span style='color:#ffd47a; font-size:13px; font-weight:800;'>%1：</span><br>"
            "阵营：%2<br>定位：%3<br>技能：%4 — %5")
            .arg(name)
            .arg(camp)
            .arg(role)
            .arg(skill)
            .arg(description), row);
        info->setTextFormat(Qt::RichText);
        info->setObjectName("sectionText");
        info->setWordWrap(true);
        rowLayout->addWidget(info, 1);
        unitsLayout->addWidget(row);
    };

    addUnit("Fighter", QString::fromUtf8("战士"), QString::fromUtf8("王国"), QString::fromUtf8("近战前排，适合承受伤害并打出范围输出"),
            QString::fromUtf8("旋风斩"), QString::fromUtf8("对周围所有敌人造成 2 倍攻击力伤害"));
    addUnit("Mage", QString::fromUtf8("法师"), QString::fromUtf8("奥术"), QString::fromUtf8("技能爆发与控制核心，需要保护施法空间"),
            QString::fromUtf8("寒冰箭"), QString::fromUtf8("对目标造成 150 伤害并眩晕 3 秒"));
    addUnit("Archer", QString::fromUtf8("游侠"), QString::fromUtf8("自然"), QString::fromUtf8("后排持续输出，依靠射程和连击压低敌方血线"),
            QString::fromUtf8("齐射"), QString::fromUtf8("向随机敌人连发 3 支箭，每支造成攻击力伤害"));
    addUnit("Knight", QString::fromUtf8("骑士"), QString::fromUtf8("王国"), QString::fromUtf8("坚固前排，能为自己和附近友军提供护盾"),
            QString::fromUtf8("铁壁"), QString::fromUtf8("获得 30% 最大生命值的护盾，周围友军获得 10% 护盾"));
    addUnit("Priest", QString::fromUtf8("祭司"), QString::fromUtf8("圣光"), QString::fromUtf8("团队治疗单位，适合保护核心阵容续航"),
            QString::fromUtf8("圣光术"), QString::fromUtf8("治愈所有友方单位 150 生命值"));
    addUnit("Assassin", QString::fromUtf8("刺客"), QString::fromUtf8("暗影"), QString::fromUtf8("切入后排，优先威胁敌方远程和脆皮单位"),
            QString::fromUtf8("暗影打击"), QString::fromUtf8("瞬移至最远敌人身旁，造成 3 倍攻击力伤害"));

    contentLayout->addWidget(unitsCard);
    contentLayout->addStretch();
    scroll->setWidget(content);
    rootLayout->addWidget(scroll, 1);

    auto* okBtn = new QPushButton(QString::fromUtf8("我已知晓规则"), &dialog);
    okBtn->setStyleSheet(kCombatBtnStyle);
    okBtn->setFixedWidth(180);
    connect(okBtn, &QPushButton::clicked, &dialog, &QDialog::accept);
    auto* btnRow = new QHBoxLayout();
    btnRow->addStretch();
    btnRow->addWidget(okBtn);
    btnRow->addStretch();
    rootLayout->addLayout(btnRow);

    dialog.exec();
}

//重置游戏
void GameWindow::onStartNewGame() {
    clearUnitPopupHandle();
    m_game->reset();
    m_combatBtn->setEnabled(true);
    m_statusLabel->setText(QString::fromUtf8("新游戏开始，请布置阵容。"));
    m_loadingProgress = 0;
    if (m_loadingBar) m_loadingBar->setValue(0);
    if (m_loadingText) m_loadingText->setText(QString::fromUtf8("正在进入暗影竞技场... 0%"));
    showLoadingPage();
    if (m_loadingTimer) m_loadingTimer->start(35);
}

//开始战斗阶段
void GameWindow::onStartCombat() {
    m_game->startCombat();
}

//打开保存文件对话框，调用 Game::saveGame()，根据结果更新底部状态
void GameWindow::onSaveGame() {
    QFileDialog dialog(this, QString::fromUtf8("保存游戏"), saveDirPath(),
                       QString::fromUtf8("存档文件 (*.json);;所有文件 (*)"));
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setDefaultSuffix("json");
    dialog.setOption(QFileDialog::DontUseNativeDialog, true);
    dialog.selectFile(QString::fromUtf8("synera_save.json"));
    if (dialog.exec() != QDialog::Accepted) return;
    const QString path = dialog.selectedFiles().isEmpty() ? QString() : dialog.selectedFiles().first();
    if (path.isEmpty()) return;
    if (m_game->saveGame(path))
        m_statusLabel->setText(QString::fromUtf8("存档成功: %1").arg(path));
    else
        m_statusLabel->setText(QString::fromUtf8("存档失败！"));
}

//打开读取文件对话框，调用 Game::loadGame()，成功后切到游戏页，根据当前阶段决定战斗按钮是否可用
void GameWindow::onLoadGame() {
    QFileDialog dialog(this, QString::fromUtf8("读取存档"), saveDirPath(),
                       QString::fromUtf8("存档文件 (*.json);;所有文件 (*)"));
    dialog.setAcceptMode(QFileDialog::AcceptOpen);
    dialog.setFileMode(QFileDialog::ExistingFile);
    dialog.setOption(QFileDialog::DontUseNativeDialog, true);
    if (dialog.exec() != QDialog::Accepted) return;
    const QString path = dialog.selectedFiles().isEmpty() ? QString() : dialog.selectedFiles().first();
    if (path.isEmpty()) return;
    if (m_game->loadGame(path)) {
        clearUnitPopupHandle();
        m_statusLabel->setText(QString::fromUtf8("读档成功: %1").arg(path));
        m_combatBtn->setEnabled(!m_game->gameFinished() && m_game->phase() == GamePhase::Prep);
        showGamePage();
    } else {
        m_statusLabel->setText(QString::fromUtf8("读档失败！"));
        QMessageBox::warning(this, QString::fromUtf8("读档失败"),
                             QString::fromUtf8("无法读取该存档文件，请确认文件存在且内容是有效的 Synera JSON 存档。"));
    }
}

//确认后重置游戏，防止误点导致进度丢失
void GameWindow::onResetGame() {
    auto ans = QMessageBox::question(this,
        QString::fromUtf8("重置游戏"),
        QString::fromUtf8("确定要重置游戏吗？所有进度将丢失。"),
        QMessageBox::Yes | QMessageBox::No);
    if (ans == QMessageBox::Yes) {
        clearUnitPopupHandle();
        m_game->reset();
    }
}

//单位属性弹窗控制
void GameWindow::hideUnitPopup() {
    if (m_unitHoverTimer)
        m_unitHoverTimer->stop();
    m_hoverUnit = nullptr;
    if (m_unitPopup)
        m_unitPopup->hide();
    m_unitPopupUnitId = -1;
    if (m_unitPanelTitle)
        m_unitPanelTitle->setText(QString::fromUtf8("单位属性"));
    if (m_unitPanelStats)
        m_unitPanelStats->setText(QString::fromUtf8("将鼠标在单位上停留 2 秒，属性会显示在这里或单位旁边。"));
}

void GameWindow::clearUnitPopupHandle() {
    m_unitPopup = nullptr;
    m_unitPopupUnitId = -1;
    if (m_unitPanelTitle)
        m_unitPanelTitle->setText(QString::fromUtf8("单位属性"));
    if (m_unitPanelStats)
        m_unitPanelStats->setText(QString::fromUtf8("将鼠标在单位上停留 2 秒，属性会显示在这里或单位旁边。"));
}

void GameWindow::updateUnitPanel(Unit* unit) {
    if (m_unitHoverTimer)
        m_unitHoverTimer->stop();
    m_hoverUnit = unit;

    if (!unit || !m_game || m_game->phase() != GamePhase::Prep) {
        hideUnitPopup();
        return;
    }

    if (m_unitHoverTimer)
        m_unitHoverTimer->start(2000);
}

//真正构造和显示单位属性
void GameWindow::showUnitPanelNow(Unit* unit) {
    if (!unit || !m_game || !m_game->scene() || m_game->phase() != GamePhase::Prep) {
        hideUnitPopup();
        return;
    }

    QString owner = unit->owner() == Owner::PlayerCtrl
        ? QString::fromUtf8("己方")
        : QString::fromUtf8("敌方");
    QString traits;
    for (Trait t : unit->traits())
        traits += Synergy::traitName(t) + " ";
    QString equips;
    for (int i = 0; i < unit->equipSlots(); ++i) {
        const Equipment& eq = unit->equip(i);
        equips += eq.isValid() ? eq.name() : QString::fromUtf8("空");
        if (i + 1 < unit->equipSlots()) equips += " / ";
    }

    if (!m_unitPopup) {
        auto* panel = new QWidget();
        panel->setAttribute(Qt::WA_TranslucentBackground, false);
        panel->setFixedWidth(268);
        panel->setStyleSheet(R"(
            QWidget {
                background:qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #253052, stop:1 #11172a);
                border:1px solid #7082d8;
                border-radius:10px;
            }
            QLabel {
                background:transparent;
                border:0;
            }
        )");
        auto* layout = new QVBoxLayout(panel);
        layout->setContentsMargins(10, 8, 10, 8);
        layout->setSpacing(4);
        auto* title = new QLabel(panel);
        title->setObjectName("popupTitle");
        title->setStyleSheet("color:#ffd47a; font-size:13px; font-weight:bold;");
        auto* stats = new QLabel(panel);
        stats->setObjectName("popupStats");
        stats->setWordWrap(true);
        stats->setFixedWidth(246);
        stats->setStyleSheet("color:#e7edff; font-size:10px; line-height:135%;");
        layout->addWidget(title);
        layout->addWidget(stats);
        m_unitPopup = m_game->scene()->addWidget(panel);
        m_unitPopup->setZValue(1000);
    }

    auto* panel = qobject_cast<QWidget*>(m_unitPopup->widget());
    auto* title = panel ? panel->findChild<QLabel*>("popupTitle") : nullptr;
    auto* stats = panel ? panel->findChild<QLabel*>("popupStats") : nullptr;
    if (!panel || !title || !stats) return;

    title->setText(QString::fromUtf8("%1 ★%2 [%3]")
        .arg(unit->displayName())
        .arg(unit->starLevel())
        .arg(owner));
    stats->setText(QString::fromUtf8(
        "生命 HP：%1 / %2\n"
        "攻击 ATK：%5   距离 Range：%6\n"
        "当前法力 Mana：%3\n"
        "最大法力 Max Mana：%4\n"
        "阵营：%7   羁绊：%8\n"
        "装备：%9\n"
        "状态/Buff：%10\n"
        "技能：%11\n%12")
        .arg(unit->hp()).arg(unit->maxHp())
        .arg(unit->mana()).arg(unit->maxMana())
        .arg(unit->atk())
        .arg(unit->range())
        .arg(unit->campName())
        .arg(traits.trimmed())
        .arg(equips)
        .arg(unit->buffSummary())
        .arg(unit->skillName())
        .arg(unit->skillDescription()));
    panel->adjustSize();
    m_unitPopup->resize(panel->size());

    const QPointF unitPos = m_game->unitScenePos(unit);
    if (unitPos.isNull()) {
        if (m_unitPopup)
            m_unitPopup->hide();
        m_unitPopupUnitId = unit->id();
        if (m_unitPanelTitle)
            m_unitPanelTitle->setText(QString::fromUtf8("%1 ★%2 [%3]")
                .arg(unit->displayName())
                .arg(unit->starLevel())
                .arg(owner));
        if (m_unitPanelStats)
            m_unitPanelStats->setText(stats->text());
        return;
    }

    QRectF sceneRect = m_game->scene()->sceneRect();
    QSizeF popupSize = m_unitPopup->boundingRect().size();
    QPointF popupPos = unitPos + QPointF(52, -118);
    if (popupPos.x() + popupSize.width() > sceneRect.right() - 8)
        popupPos.setX(unitPos.x() - popupSize.width() - 52);
    if (popupPos.y() < sceneRect.top() + 8)
        popupPos.setY(sceneRect.top() + 8);
    if (popupPos.y() + popupSize.height() > sceneRect.bottom() - 8)
        popupPos.setY(sceneRect.bottom() - popupSize.height() - 8);
    if (popupPos.x() < sceneRect.left() + 8)
        popupPos.setX(sceneRect.left() + 8);

    m_unitPopup->setPos(popupPos);
    m_unitPopup->show();
    m_unitPopupUnitId = unit->id();
    if (m_unitPanelTitle)
        m_unitPanelTitle->setText(QString::fromUtf8("单位属性"));
    if (m_unitPanelStats)
        m_unitPanelStats->setText(QString::fromUtf8("属性框已显示在选中单位旁边。"));
}

//显示每回合结算弹窗
void GameWindow::showRoundResult(bool playerWon, int round, int goldGained, int hpLost, const QString& detail) {
    QDialog dialog(this);
    dialog.setWindowTitle(QString::fromUtf8("回合结算"));
    dialog.setModal(true);
    dialog.setFixedSize(380, 300);

    const QString accent = playerWon ? QStringLiteral("#65f49c") : QStringLiteral("#ff7d7d");
    const QString titleText = playerWon ? QStringLiteral("ROUND WON") : QStringLiteral("ROUND LOST");
    const QString subtitle = playerWon ? QString::fromUtf8("本轮胜利") : QString::fromUtf8("本轮失败");
    dialog.setStyleSheet(QString::fromUtf8(R"(
        QDialog {
            background:qradialgradient(cx:0.5, cy:0.2, radius:1.0, stop:0 #273153, stop:0.65 #11182b, stop:1 #080b15);
            border:1px solid #4d5d95;
        }
        QLabel { background:transparent; border:0; }
        QLabel#roundTitle {
            color:%1;
            font-family:'Impact','Arial Black','Microsoft YaHei UI';
            font-size:34px;
            font-weight:900;
            letter-spacing:2px;
        }
        QLabel#roundSub { color:#edf2ff; font-size:17px; font-weight:800; }
        QLabel#roundStats { color:#d8e2ff; font-size:14px; line-height:150%; }
        QPushButton {
            background:qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #d9a441, stop:1 #664018);
            color:#fff6d7; border:1px solid #ffd47a; border-radius:11px;
            padding:8px 24px; font-size:14px; font-weight:800;
        }
        QPushButton:hover { background:#b9802d; }
    )").arg(accent));

    auto* root = new QVBoxLayout(&dialog);
    root->setContentsMargins(24, 22, 24, 22);
    root->setSpacing(10);

    auto* title = new QLabel(titleText, &dialog);
    title->setObjectName("roundTitle");
    title->setAlignment(Qt::AlignCenter);
    root->addWidget(title);

    auto* sub = new QLabel(QString::fromUtf8("第 %1 轮 · %2").arg(round).arg(subtitle), &dialog);
    sub->setObjectName("roundSub");
    sub->setAlignment(Qt::AlignCenter);
    root->addWidget(sub);

    QString statsText = QString::fromUtf8("金币 +%1").arg(goldGained);
    if (hpLost > 0)
        statsText += QString::fromUtf8("\n生命 -%1").arg(hpLost);
    if (!detail.trimmed().isEmpty())
        statsText += QString::fromUtf8("\n%1").arg(detail.trimmed());
    auto* stats = new QLabel(statsText, &dialog);
    stats->setObjectName("roundStats");
    stats->setAlignment(Qt::AlignCenter);
    stats->setWordWrap(true);
    root->addWidget(stats, 1);

    auto* okBtn = new QPushButton(QString::fromUtf8("继续"), &dialog);
    connect(okBtn, &QPushButton::clicked, &dialog, &QDialog::accept);
    root->addWidget(okBtn, 0, Qt::AlignCenter);
    dialog.exec();
}

//游戏结束最终结算弹窗
void GameWindow::onGameOver(bool playerWon) {
    const QString result = playerWon
        ? QString::fromUtf8("VICTORY")
        : QString::fromUtf8("GAME OVER");
    const QString resultCn = playerWon
        ? QString::fromUtf8("玩家胜利")
        : QString::fromUtf8("玩家失败");
    const QString reason = m_game->hp() <= 0
        ? QString::fromUtf8("生命值归零")
        : QString::fromUtf8("达到本局最大轮数");
    const QString accent = playerWon ? QStringLiteral("#63f59a") : QStringLiteral("#aeb4c4");
    const QString glow = playerWon ? QStringLiteral("#1c6f3e") : QStringLiteral("#3b4151");

    QDialog dialog(this);
    dialog.setWindowTitle(QString::fromUtf8("游戏结算"));
    dialog.setModal(true);
    dialog.setFixedSize(460, 420);
    dialog.setStyleSheet(QString::fromUtf8(R"(
        QDialog {
            background:qradialgradient(cx:0.5, cy:0.15, radius:1.0, stop:0 #263052, stop:0.55 #12182b, stop:1 #090c17);
            border:1px solid #4d5d95;
        }
        QLabel { background:transparent; border:0; }
        QFrame#resultCard {
            background:rgba(10, 14, 28, 185);
            border:1px solid #6574c8;
            border-radius:18px;
        }
        QLabel#resultTitle {
            color:%1;
            background:qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 %2, stop:1 #101522);
            border:2px solid %1;
            border-radius:14px;
            padding:14px 18px;
            font-family:'Impact','Arial Black','Microsoft YaHei UI';
            font-size:42px;
            font-weight:900;
            letter-spacing:3px;
        }
        QLabel#resultSubtitle {
            color:#f1f4ff;
            font-size:18px;
            font-weight:800;
        }
        QLabel#resultStats {
            color:#cfd8ff;
            font-size:13px;
            line-height:145%;
        }
        QPushButton {
            color:#edf2ff;
            border-radius:12px;
            padding:10px 22px;
            font-size:14px;
            font-weight:800;
        }
        QPushButton#replayBtn {
            background:qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #39d978, stop:1 #166c3c);
            border:1px solid #8bffb3;
        }
        QPushButton#replayBtn:hover { background:#2ccf70; }
        QPushButton#quitBtn {
            background:qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #3a4054, stop:1 #171b28);
            border:1px solid #7b849d;
        }
        QPushButton#quitBtn:hover { background:#4a526b; }
    )").arg(accent, glow));

    auto* root = new QVBoxLayout(&dialog);
    root->setContentsMargins(24, 24, 24, 24);
    root->setSpacing(14);

    auto* card = new QFrame(&dialog);
    card->setObjectName("resultCard");
    auto* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(22, 22, 22, 22);
    cardLayout->setSpacing(14);

    auto* title = new QLabel(result, card);
    title->setObjectName("resultTitle");
    title->setAlignment(Qt::AlignCenter);
    cardLayout->addWidget(title);

    auto* subtitle = new QLabel(resultCn, card);
    subtitle->setObjectName("resultSubtitle");
    subtitle->setAlignment(Qt::AlignCenter);
    cardLayout->addWidget(subtitle);

    auto* stats = new QLabel(QString::fromUtf8(
        "结束原因：%1\n"
        "最终比分：胜 %2 - 负 %3\n"
        "完成轮数：%4 / %5\n"
        "剩余生命：%6")
        .arg(reason)
        .arg(m_game->playerWins())
        .arg(m_game->playerLosses())
        .arg(qMin(m_game->playerWins() + m_game->playerLosses(), m_game->maxRounds()))
        .arg(m_game->maxRounds())
        .arg(m_game->hp()), card);
    stats->setObjectName("resultStats");
    stats->setAlignment(Qt::AlignCenter);
    cardLayout->addWidget(stats);

    root->addWidget(card, 1);

    auto* btnRow = new QHBoxLayout();
    btnRow->setSpacing(14);
    auto* replayBtn = new QPushButton(QString::fromUtf8("再来一局"), &dialog);
    replayBtn->setObjectName("replayBtn");
    auto* quitBtn = new QPushButton(QString::fromUtf8("退出游戏"), &dialog);
    quitBtn->setObjectName("quitBtn");
    btnRow->addWidget(replayBtn);
    btnRow->addWidget(quitBtn);
    root->addLayout(btnRow);

    enum class EndAction { None, Replay, Quit };
    EndAction action = EndAction::None;
    connect(replayBtn, &QPushButton::clicked, &dialog, [&]{ action = EndAction::Replay; dialog.accept(); });
    connect(quitBtn, &QPushButton::clicked, &dialog, [&]{ action = EndAction::Quit; dialog.accept(); });

    m_combatBtn->setEnabled(false);
    dialog.exec();

    if (action == EndAction::Replay) {
        clearUnitPopupHandle();
        m_game->reset();
        m_combatBtn->setEnabled(true);
        m_statusLabel->setText(QString::fromUtf8("新游戏开始，请布置阵容。"));
        showGamePage();
    } else if (action == EndAction::Quit) {
        QApplication::quit();
    }
}

//非准备阶段隐藏单位属性弹窗，只有准备阶段可以点开始战斗
void GameWindow::onPhaseChanged(GamePhase phase) {
    bool inPrep = (phase == GamePhase::Prep);
    if (!inPrep)
        hideUnitPopup();
    m_combatBtn->setEnabled(inPrep);
    m_combatBtn->setText(phase == GamePhase::Combat
        ? QString::fromUtf8("⚔ 战斗中...")
        : QString::fromUtf8("▶ 开始战斗"));
}
