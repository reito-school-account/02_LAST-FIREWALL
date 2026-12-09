#ifndef PLAYER_H_
#define PLAYER_H_

#include "Buff.h"
#include <gslib.h>

extern const char PLAYER_NAME[];
extern const float PLAYER_ATTACK_RANGE;
extern const float PLAYER_ATTACK_ARC_DEGREES;
extern const float PLAYER_COLLISION_RADIUS;
extern const int PLAYER_EXP_PER_KILL;
extern const int PLAYER_EXP_PER_LEVEL;
extern const float PLAYER_EXP_PICKUP_RADIUS;
extern const float OVERCLOCK_SECONDS;
extern const float OVERCLOCK_DEBUFF_SECONDS;

//	プレイヤーの性能を表す構造体
struct PlayerStats
{
	int maxHp;
	float moveSpeed;
	int attackPower;
};

//	プレイヤーの状態を表す構造体
struct Player
{
	GSvector2 position;
	PlayerStats stats;
	int hp;
	int experience;
	float attackCooldown;
	float damageCooldown;
	GSvector2 facing;            // 向いている方向（長さ1）。マウスカーソルの方を向く
	int buffLevel[BUFF_COUNT];  // 強化フェーズで取ったバフのレベル（0〜BUFF_MAX_LEVEL）
	float overclockSeconds;      // オーバークロックの残り時間
	float debuffSeconds;         // オーバークロック後のデバフの残り時間
	bool overclockUsed;          // 1ステージ1回しか使えない
};

PlayerStats Player_MakeStats(int hpLevel, int speedLevel, int attackLevel);
void Player_Reset(Player& player, GSvector2 spawn, PlayerStats stats);
void Player_Update(Player& player, const GSrect& bounds, float deltaSeconds);
bool Player_CanAttack(const Player& player);
void Player_OnAttack(Player& player);
void Player_TakeDamage(Player& player, int damage);
void Player_Heal(Player& player, int amount);
// 前方攻撃が当たる位置か。扇形（射程と角度）の中にあれば true。radius は敵の大きさぶんの余裕。
bool Player_IsInAttackArc(const Player& player, GSvector2 target, float radius);
void Player_Draw(const Player& player);

// バフとオーバークロックを反映した、現在の性能。
float Player_MoveSpeed(const Player& player);
int Player_AttackPower(const Player& player);
float Player_PickupRadius(const Player& player);

// オーバークロック中は上昇、終了後のデバフ中は低下、それ以外は 1.0。
// オブザーバーにも同じ倍率を使う。
float Player_OverclockScale(const Player& player);
bool Player_IsOverclockReady(const Player& player);

#endif
