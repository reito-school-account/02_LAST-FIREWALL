#include "Buff.h"

#include <cstdio>

namespace
{
	// 1レベルごとの効果量。調整するときはここだけ触る。
	constexpr float SPEED_PER_LEVEL = 0.10f;         // 移動速度 +10％
	constexpr float ATTACK_PER_LEVEL = 0.20f;        // 攻撃力 +20％
	constexpr float DEFENSE_PER_LEVEL = 0.10f;       // 被ダメージ -10％（Lv5で半分）
	constexpr float ATTACK_SPEED_PER_LEVEL = 0.15f;  // 攻撃間隔が短くなる割合 +15％
	constexpr int PLAYER_DRAIN_PER_LEVEL = 2;        // 1体倒すごとのプレイヤー回復量
	constexpr int CORE_DRAIN_PER_LEVEL = 2;          // 1体倒すごとのコア回復量
	constexpr float CORE_HP_PER_LEVEL = 0.20f;       // コア最大HP +20％
	constexpr float PICKUP_PER_LEVEL = 0.50f;        // 経験値の取得半径 +50％

	const char* const BUFF_NAMES[BUFF_COUNT] = {
		"スピード",
		"攻撃力",
		"防御力",
		"攻撃スピード",
		"キラードレイン（自機）",
		"キラードレイン（コア）",
		"コア防御",
		"経験値取得範囲"
	};

	int Percent(float rate)
	{
		return static_cast<int>(rate * 100.0f + 0.5f);
	}
}

const char* Buff_Name(int kind)
{
	return kind >= 0 && kind < BUFF_COUNT ? BUFF_NAMES[kind] : "";
}

void Buff_Describe(int kind, int level, char* text, int textSize)
{
	switch (kind)
	{
	case BUFF_SPEED:
		std::snprintf(text, textSize, "移動速度 +%d％", Percent(SPEED_PER_LEVEL * level));
		break;
	case BUFF_ATTACK:
		std::snprintf(text, textSize, "攻撃力 +%d％", Percent(ATTACK_PER_LEVEL * level));
		break;
	case BUFF_DEFENSE:
		std::snprintf(text, textSize, "被ダメージ -%d％", Percent(DEFENSE_PER_LEVEL * level));
		break;
	case BUFF_ATTACK_SPEED:
		std::snprintf(text, textSize, "攻撃速度 +%d％", Percent(ATTACK_SPEED_PER_LEVEL * level));
		break;
	case BUFF_DRAIN_PLAYER:
		std::snprintf(text, textSize, "撃破で自機 +%d 回復", Buff_PlayerDrain(level));
		break;
	case BUFF_DRAIN_CORE:
		std::snprintf(text, textSize, "撃破でコア +%d 回復", Buff_CoreDrain(level));
		break;
	case BUFF_CORE_DEFENSE:
		std::snprintf(text, textSize, "コア耐久 +%d％", Percent(CORE_HP_PER_LEVEL * level));
		break;
	case BUFF_PICKUP_RANGE:
		std::snprintf(text, textSize, "取得範囲 +%d％", Percent(PICKUP_PER_LEVEL * level));
		break;
	default:
		text[0] = '\0';
		break;
	}
}

float Buff_SpeedScale(int level) { return 1.0f + SPEED_PER_LEVEL * level; }
float Buff_AttackScale(int level) { return 1.0f + ATTACK_PER_LEVEL * level; }
float Buff_DamageTakenScale(int level) { return 1.0f - DEFENSE_PER_LEVEL * level; }
float Buff_AttackSpeedScale(int level) { return 1.0f + ATTACK_SPEED_PER_LEVEL * level; }
int Buff_PlayerDrain(int level) { return PLAYER_DRAIN_PER_LEVEL * level; }
int Buff_CoreDrain(int level) { return CORE_DRAIN_PER_LEVEL * level; }
float Buff_CoreHpScale(int level) { return 1.0f + CORE_HP_PER_LEVEL * level; }
float Buff_PickupScale(int level) { return 1.0f + PICKUP_PER_LEVEL * level; }
