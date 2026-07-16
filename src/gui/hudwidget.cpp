#include "gui/hudwidget.h"
#include <QFont>
#include <QtGlobal>

//构造函数
HudWidget::HudWidget(Game* game, QWidget* parent)
    : QWidget(parent), m_game(game)
{
    //样式设置
    setObjectName("hudWidget");
    setStyleSheet(R"(
        QWidget#hudWidget {
            background:qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #222945, stop:1 #12172a);
            border:1px solid #4d5d95;
            border-radius:14px;
        }
    )");

    //主布局，垂直排列所有状态标签
    auto* layout = new QVBoxLayout(this);
    layout->setSpacing(7);
    layout->setContentsMargins(10, 10, 10, 10);

    //作用：封装创建统一样式标签的逻辑，避免重复代码
    auto makeLabel = [&](const QString& text) {
        auto* l = new QLabel(text, this);
        l->setFixedHeight(37);
        l->setStyleSheet(R"(
            QLabel {
                color:#edf3ff;
                background:rgba(8, 12, 24, 120);
                border:1px solid rgba(117, 134, 206, 90);
                border-radius:9px;
                padding:5px 8px;
                font-size:13px;
                font-weight:600;
            }
        )");
        layout->addWidget(l);
        return l;
    };

    //初始化标签
    m_phaseLabel = makeLabel(QString::fromUtf8("阶段：准备"));
    m_roundLabel = makeLabel(QString::fromUtf8("比赛轮数：- / -"));
    m_scoreLabel = makeLabel(QString::fromUtf8("比分：胜 0 - 负 0"));
    m_hpLabel    = makeLabel(QString::fromUtf8("生命：100"));
    m_goldLabel  = makeLabel(QString::fromUtf8("金币：10"));
    m_popLabel   = makeLabel(QString::fromUtf8("人口：0 / 3"));
    m_msgLabel   = makeLabel("");
    m_msgLabel->setFixedHeight(40);
    m_msgLabel->setWordWrap(true);
    m_msgLabel->setStyleSheet(R"(
        QLabel {
            color:#b7ffd0;
            background:rgba(14, 45, 32, 130);
            border:1px solid rgba(126, 255, 170, 100);
            border-radius:9px;
            padding:6px 8px;
            font-size:11px;
            font-weight:600;
        }
    )");

    layout->addStretch();

    //信号连接，作用：当游戏阶段、金币、生命、人口、回合、比分、棋盘变化时自动刷新
    connect(m_game, &Game::phaseChanged,  this, &HudWidget::refresh);
    connect(m_game, &Game::goldChanged,   this, &HudWidget::refresh);
    connect(m_game, &Game::hpChanged,     this, &HudWidget::refresh);
    connect(m_game, &Game::popCapChanged, this, &HudWidget::refresh);
    connect(m_game, &Game::roundChanged,  this, &HudWidget::refresh);
    connect(m_game, &Game::scoreChanged,  this, &HudWidget::refresh);
    connect(m_game, &Game::boardChanged,  this, &HudWidget::refresh);
    connect(m_game, &Game::message, this, [this](const QString& msg){
        m_msgLabel->setText(msg);
    });

    refresh();
}

void HudWidget::refresh() {
    if (!m_game) return;

    QString phaseName;
    //阶段名称转换
    switch (m_game->phase()) {
    case GamePhase::Prep:    phaseName = QString::fromUtf8("准备");  break;
    case GamePhase::Combat:  phaseName = QString::fromUtf8("战斗");  break;
    case GamePhase::Resolve: phaseName = QString::fromUtf8("结算");  break;
    }
    //更新文本
    m_phaseLabel->setText(QString::fromUtf8("阶段：%1").arg(phaseName));
    m_roundLabel->setText(QString::fromUtf8("比赛轮数：%1 / %2")
                          .arg(qMin(m_game->round(), m_game->maxRounds()))
                          .arg(m_game->maxRounds()));
    m_scoreLabel->setText(QString::fromUtf8("比分：胜 %1 - 负 %2")
                          .arg(m_game->playerWins())
                          .arg(m_game->playerLosses()));
    m_hpLabel->setText   (QString::fromUtf8("生命：%1").arg(m_game->hp()));
    m_goldLabel->setText (QString::fromUtf8("金币：%1").arg(m_game->gold()));
    m_popLabel->setText  (QString::fromUtf8("人口：%1 / %2")
                          .arg(m_game->playerBoardCount())
                          .arg(m_game->popCap()));
}
