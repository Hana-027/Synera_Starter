#pragma once

// Board
static constexpr int BOARD_ROWS     = 8;
static constexpr int BOARD_COLS     = 8;
static constexpr int PLAYER_ROW     = 4;  // rows 4-7 belong to player
static constexpr int BENCH_SIZE     = 8;
static constexpr int SHOP_SLOTS     = 5;
static constexpr int EQUIP_POOL_MAX = 8;

// Combat (60 fps)
static constexpr int FPS                = 60;  //每秒60帧
static constexpr int COMBAT_INTERVAL_MS = 50;  //战斗计时器每 50 毫秒刷新一次，方便界面展示
static constexpr int DEF_ATTACK_CD      = 60;  //默认攻击冷却为 60 帧，也就是约 1 秒攻击一次
static constexpr int DEF_MOVE_CD        = 20;  //默认移动冷却为 20 帧，约三分之一秒移动一格
static constexpr int MANA_PER_ATTACK    = 10;  //每次普通攻击获得 10 点法力

// Economy
static constexpr int INIT_GOLD     = 10;//初始金币为 10
static constexpr int INIT_HP       = 100;//初始生命值为 100
static constexpr int INIT_POP_CAP  = 3;//初始人口上限为 3
static constexpr int MAX_POP_CAP   = 8;//最大人口上限为 8
static constexpr int UNIT_COST     = 3;//购买单位花费 3 金币
static constexpr int REFRESH_COST  = 2;//刷新商店花费 2 金币
static constexpr int LEVEL_UP_COST = 4;//升级人口花费 4 金币
static constexpr int GOLD_WIN      = 5;//胜利奖励金币
static constexpr int GOLD_LOSE     = 3;//失败补偿金币
static constexpr int ROUND_BONUS   = 1;//每轮额外奖励金币的基础值

// Interest (Phase 4)
static constexpr int INTEREST_DIV = 10;//每 10 金币提供 1 点利息
static constexpr int INTEREST_MAX =  5;//利息最多 5 金币

static constexpr int MAX_MATCH_ROUNDS = 5;//一局游戏最多 5 轮，达到最大轮数后会结算胜负

// Star system
static constexpr int   MERGE_COUNT = 3;//三个同名同星单位合成一个高星单位
static constexpr int   MAX_STAR    = 3;//最高 3 星
static constexpr float STAR2_MULT  = 1.75f;//二星平均倍率
static constexpr float STAR3_MULT  = 2.80f;//三星平均倍率
static constexpr float STAR2_HP_MULT = 2.0f;//二星生命倍率
static constexpr float STAR3_HP_MULT = 9.0f;//三星生命倍率
static constexpr float STAR2_ATK_MULT = 2.0f;//二星攻击倍率
static constexpr float STAR3_ATK_MULT = 4.0f;//三星攻击倍率
static constexpr float STAR2_MANA_MULT = 1.2f;//二星最大法力倍率
static constexpr float STAR3_MANA_MULT = 1.4f;//三星最大法力倍率
static constexpr float STAR2_SKILL_MULT = 2.0f;//二星技能倍率
static constexpr float STAR3_SKILL_MULT = 3.0f;//三星技能倍率
static constexpr float STAR2_ATTACK_CD_MULT = 0.85f;//二星攻击冷却倍率
static constexpr float STAR3_ATTACK_CD_MULT = 0.70f;//三星攻击冷却倍率
static constexpr int   STAR2_MANA_PER_ATTACK = 20;//二星法力增加倍率
static constexpr int   STAR3_MANA_PER_ATTACK = 35;//三星法力增加倍率
