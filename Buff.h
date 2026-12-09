#ifndef BUFF_H_
#define BUFF_H_

// 強化フェーズで選べるバフ。どれも最大 BUFF_MAX_LEVEL まで。
constexpr int BUFF_MAX_LEVEL = 5;

enum BuffKind
{
	BUFF_SPEED,         // 移動速度
	BUFF_ATTACK,        // 攻撃力（プレイヤーとオブザーバー）
	BUFF_DEFENSE,       // 防御力（プレイヤーの被ダメージ軽減）
	BUFF_ATTACK_SPEED,  // 攻撃スピード（プレイヤーとオブザーバー）
	BUFF_DRAIN_PLAYER,  // キラードレイン：敵を倒すとプレイヤー回復
	BUFF_DRAIN_CORE,    // キラードレイン：敵を倒すとコア回復
	BUFF_CORE_DEFENSE,  // コアの耐久力増加
	BUFF_PICKUP_RANGE,  // 経験値の取得範囲
	BUFF_COUNT
};

const char* Buff_Name(int kind);
// level 段階めの効果を text に書く（例：「移動速度 +30％」）。
void Buff_Describe(int kind, int level, char* text, int textSize);

// level は 0（未取得）〜 BUFF_MAX_LEVEL。
float Buff_SpeedScale(int level);
float Buff_AttackScale(int level);
float Buff_DamageTakenScale(int level);
float Buff_AttackSpeedScale(int level);
int Buff_PlayerDrain(int level);
int Buff_CoreDrain(int level);
float Buff_CoreHpScale(int level);
float Buff_PickupScale(int level);

#endif
