#include "gui/synergywidget.h"
#include "core/synergy.h"
#include <QScrollArea>

//构造函数
SynergyWidget::SynergyWidget(Game* game, QWidget* parent)
    : QWidget(parent), m_game(game)
{
    setObjectName("synergyWidget");//命名
    setFixedHeight(118);//设置高度为118
    //设置深紫蓝背景、边框、滚动条样式
    setStyleSheet(R"(
        QWidget#synergyWidget {
            background:qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #211f3f, stop:1 #111729);
            border:1px solid #4d5d95;
            border-radius:14px;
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
            width:8px;
            border-radius:4px;
        }
        QScrollBar::handle:vertical {
            background:#46527d;
            border-radius:4px;
            min-height:22px;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height:0;
        }
    )");

    m_layout = new QVBoxLayout(this);
    m_layout->setSpacing(5);
    m_layout->setContentsMargins(10, 10, 10, 10);
    
    //标题
    m_titleLabel = new QLabel(QString::fromUtf8("✦ 羁绊共鸣"), this);
    m_titleLabel->setStyleSheet("color:#ffd47a; background:transparent; border:0; font-size:14px; font-weight:bold;");
    m_layout->addWidget(m_titleLabel);

    //滚动区域，作用：羁绊较多时可以滚动，但不显示横向滚动条
    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setFrameShape(QFrame::NoFrame);

    auto* linesContent = new QWidget(scroll);
    linesContent->setStyleSheet("background:transparent; border:0;");
    m_linesLayout = new QVBoxLayout(linesContent);
    m_linesLayout->setSpacing(5);
    m_linesLayout->setContentsMargins(0, 0, 2, 0);

    //预创建 10 行标签，没有内容时隐藏，刷新时复用，避免频繁创建删除控件
    for (int i = 0; i < 10; ++i) {
        auto* l = new QLabel(linesContent);
        l->setStyleSheet("color:#93a0bd; background:#111629; border:1px solid #2f385f; border-radius:8px; padding:4px 7px; font-size:11px;");
        m_linesLayout->addWidget(l);
        m_lines.append(l);
        l->hide();
    }
    m_linesLayout->addStretch();
    scroll->setWidget(linesContent);
    m_layout->addWidget(scroll, 1);

    //信号连接
    connect(m_game, &Game::synergyChanged, this, &SynergyWidget::refresh);
    connect(m_game, &Game::boardChanged,   this, &SynergyWidget::refresh);

    refresh();
}

//刷新
void SynergyWidget::refresh() {
    QMap<Trait, int> counts = m_game->synergyMap();//当前每种羁绊有多少个单位

    QVector<SynergyEffect> effects = Synergy::allEffects();//所有羁绊规则和阈值
    QVector<Trait> shownTraits;

    //作用：整理一行需要显示的数据
    struct SynergyLine {
        Trait trait;
        int have{0};
        int displayThreshold{0};
        bool active{false};
    };
    QVector<SynergyLine> activeLines;
    QVector<SynergyLine> inactiveLines;

    for (const SynergyEffect& eff : effects) {
        if (shownTraits.contains(eff.trait)) continue;

        int have = counts.value(eff.trait, 0);
        if (have == 0) continue;

        int displayThreshold = 0;
        int highestThreshold = 0;
        bool active = false;
        for (const SynergyEffect& tier : effects) {
            if (tier.trait != eff.trait) continue;
            if (tier.threshold > highestThreshold)
                highestThreshold = tier.threshold;
            if (tier.threshold >= have && (displayThreshold == 0 || tier.threshold < displayThreshold))
                displayThreshold = tier.threshold;
            if (have >= tier.threshold)
                active = true;
        }
        if (displayThreshold == 0)
            displayThreshold = highestThreshold;

        SynergyLine line{eff.trait, have, displayThreshold, active};
        if (active)
            activeLines.append(line);
        else
            inactiveLines.append(line);
        shownTraits.append(eff.trait);
    }//活跃/未活跃分组，作用：激活的羁绊排在前面，未激活的排在后面

    QVector<SynergyLine> orderedLines = activeLines;
    orderedLines += inactiveLines;

    int lineIdx = 0;
    for (const SynergyLine& line : orderedLines) {
        if (lineIdx >= m_lines.size()) break;

        //显示文本
        QString text = QString::fromUtf8("%1  %2/%3  %4")
            .arg(line.active ? QString::fromUtf8("◆") : QString::fromUtf8("◇"))
            .arg(line.have)
            .arg(line.displayThreshold)
            .arg(Synergy::traitName(line.trait));
        m_lines[lineIdx]->setText(text);
        m_lines[lineIdx]->setStyleSheet(
            line.active ? "color:#ccffe0; background:#1d3b2f; border:1px solid #7effaa; border-radius:8px; padding:4px 7px; font-size:11px; font-weight:bold;"
                        : "color:#93a0bd; background:#111629; border:1px solid #2f385f; border-radius:8px; padding:4px 7px; font-size:11px;");
        m_lines[lineIdx]->show();
        ++lineIdx;
    }

    // Hide unused lines
    for (int i = lineIdx; i < m_lines.size(); ++i)
        m_lines[i]->hide();
}
