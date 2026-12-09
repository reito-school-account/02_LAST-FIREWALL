#include "player.h"
#include "ui.h"
#include <GSgraphics_util.h>
#include <cmath>

const char PLAYER_NAME[] = "ディフェンダー";

// ディフェンダーの調整値。距離はピクセル、時間は秒。
const float PLAYER_ATTACK_RANGE = 130.0f;     // 前方攻撃の届く距離（目の前）
const float PLAYER_ATTACK_ARC_DEGREES = 100.0f; // 前方攻撃の扇形の開き（全体の角度）
const float PLAYER_COLLISION_RADIUS = 12.0f;  // 敵との接触判定と画面端の余白に使う半径
const int PLAYER_EXP_PER_KILL = 10;           // 敵1体が落とす経験値
const int PLAYER_EXP_PER_LEVEL = 50;          // 1レベル上がるのに必要な経験値
const float PLAYER_EXP_PICKUP_RADIUS = 26.0f; // 経験値を拾える距離
const float OVERCLOCK_SECONDS = 15.0f;        // オーバークロックの持続時間
const float OVERCLOCK_DEBUFF_SECONDS = 5.0f;  // 終わったあとのデバフの持続時間

namespace
{
	// 強化Lv 0で出撃したときの初期性能
	constexpr int BASE_MAX_HP = 100;                    // 最大HP。出撃時は満タン
	constexpr float BASE_MOVE_SPEED = 295.0f;           // 移動速度（ピクセル/秒）
	constexpr int BASE_ATTACK_POWER = 20;               // 攻撃1回あたりのダメージ
	constexpr float ATTACK_INTERVAL_SECONDS = 0.45f;     // 攻撃してから次の攻撃までの時間
	constexpr float DAMAGE_IMMUNITY_SECONDS = 0.65f;     // 被弾してから次のダメージを受けるまでの時間

	// 対応する強化Lvが1上がるごとの加算値
	constexpr int MAX_HP_PER_UPGRADE = 15;              // 最大HPの増加量
	constexpr float MOVE_SPEED_PER_UPGRADE = 22.0f;     // 移動速度の増加量（ピクセル/秒）
	constexpr int ATTACK_POWER_PER_UPGRADE = 3;         // 攻撃1回あたりのダメージ増加量

	// オーバークロックの倍率。中は全性能が上がり、終わったあとは数秒間下がる。
	constexpr float OVERCLOCK_BOOST = 1.5f;
	constexpr float OVERCLOCK_DEBUFF = 0.6f;

	float ClampPosition(float value, float low, float high)
	{
		if (value < low) return low;
		if (value > high) return high;
		return value;
	}

	// 左右どちらかの Shift キーが押された瞬間に true を返す。押しっぱなしでは false。
	bool IsOverclockKeyPressed()
	{
		return gsGetKeyTrigger(GKEY_LSHIFT) || gsGetKeyTrigger(GKEY_RSHIFT);
	}

	// 視点操作
	void UpdateFacing(Player& player)
	{
		int mouseX = 0;
		int mouseY = 0;
		gsGetMouseCursorPosition(&mouseX, &mouseY);
		const float dx = mouseX - player.position.x;
		const float dy = mouseY - player.position.y;
		const float length = std::sqrt(dx * dx + dy * dy);
		if (length < 1.0f) return;
		player.facing = { dx / length, dy / length };
	}

	// オーバークロックの残り時間
	void UpdateOverclock(Player& player, float deltaSeconds)
	{
		if (player.overclockSeconds > 0.0f)
		{
			player.overclockSeconds -= deltaSeconds;
			if (player.overclockSeconds <= 0.0f)
			{
				player.overclockSeconds = 0.0f;
				player.debuffSeconds = OVERCLOCK_DEBUFF_SECONDS;
			}
		}
		else if (player.debuffSeconds > 0.0f)
		{
			player.debuffSeconds -= deltaSeconds;
			if (player.debuffSeconds < 0.0f) player.debuffSeconds = 0.0f;
		}

		if (IsOverclockKeyPressed() && Player_IsOverclockReady(player))
		{
			player.overclockUsed = true;
			player.overclockSeconds = OVERCLOCK_SECONDS;
		}
	}
}

//	プレイヤーの性能を表す構造体を作る。強化Lvに応じて性能が変わる。
PlayerStats Player_MakeStats(int hpLevel, int speedLevel, int attackLevel)
{
	return {
		BASE_MAX_HP + hpLevel * MAX_HP_PER_UPGRADE,
		BASE_MOVE_SPEED + speedLevel * MOVE_SPEED_PER_UPGRADE,
		BASE_ATTACK_POWER + attackLevel * ATTACK_POWER_PER_UPGRADE
	};
}

//	プレイヤーの状態を初期化する。出撃時に呼ぶ。
void Player_Reset(Player& player, GSvector2 spawn, PlayerStats stats)
{
	player = {};
	player.position = spawn;
	player.stats = stats;
	player.hp = stats.maxHp;
	player.facing = { 1.0f, 0.0f };
}

//	オーバークロック中は上昇、終了後のデバフ中は低下、それ以外は 1.0。
float Player_OverclockScale(const Player& player)
{
	if (player.overclockSeconds > 0.0f) return OVERCLOCK_BOOST;
	if (player.debuffSeconds > 0.0f) return OVERCLOCK_DEBUFF;
	return 1.0f;
}

//	オーバークロックが使える状態かどうか。1ステージ1回しか使えない。
bool Player_IsOverclockReady(const Player& player)
{
	return !player.overclockUsed;
}

//	バフとオーバークロックを反映した、現在の移動速度。
float Player_MoveSpeed(const Player& player)
{
	return player.stats.moveSpeed * Buff_SpeedScale(player.buffLevel[BUFF_SPEED]) * Player_OverclockScale(player);
}

//	バフとオーバークロックを反映した、現在の攻撃力。
int Player_AttackPower(const Player& player)
{
	const float power = player.stats.attackPower * Buff_AttackScale(player.buffLevel[BUFF_ATTACK]) *
		Player_OverclockScale(player);
	return power < 1.0f ? 1 : static_cast<int>(power + 0.5f);
}

//	バフとオーバークロックを反映した、現在の経験値取得範囲。
float Player_PickupRadius(const Player& player)
{
	return PLAYER_EXP_PICKUP_RADIUS * Buff_PickupScale(player.buffLevel[BUFF_PICKUP_RANGE]);
}

//	プレイヤーの状態を更新する。移動とオーバークロックの処理を行う。
void Player_Update(Player& player, const GSrect& bounds, float deltaSeconds)
{
	player.attackCooldown -= deltaSeconds;
	player.damageCooldown -= deltaSeconds;
	UpdateOverclock(player, deltaSeconds);
	UpdateFacing(player);

	const bool left = gsGetKeyState(GKEY_A) || gsGetKeyState(GKEY_LEFT);
	const bool right = gsGetKeyState(GKEY_D) || gsGetKeyState(GKEY_RIGHT);
	const bool up = gsGetKeyState(GKEY_W) || gsGetKeyState(GKEY_UP);
	const bool down = gsGetKeyState(GKEY_S) || gsGetKeyState(GKEY_DOWN);
	const float dx = static_cast<float>(right - left);
	const float dy = static_cast<float>(down - up);
	const float length = std::sqrt(dx * dx + dy * dy);

	const float travel = length > 0.0f ? Player_MoveSpeed(player) * deltaSeconds / length : 0.0f;
	const float insetX = std::fmin(PLAYER_COLLISION_RADIUS, (bounds.right - bounds.left) * 0.5f);
	const float insetY = std::fmin(PLAYER_COLLISION_RADIUS, (bounds.bottom - bounds.top) * 0.5f);
	player.position.x = ClampPosition(player.position.x + dx * travel,
		bounds.left + insetX, bounds.right - insetX);
	player.position.y = ClampPosition(player.position.y + dy * travel,
		bounds.top + insetY, bounds.bottom - insetY);
}

//	プレイヤーが攻撃できる状態かどうか。
bool Player_CanAttack(const Player& player)
{
	return player.attackCooldown <= 0.0f;
}

//	プレイヤーが攻撃したときの処理。攻撃間隔をリセットする。
void Player_OnAttack(Player& player)
{
	const float rate = Buff_AttackSpeedScale(player.buffLevel[BUFF_ATTACK_SPEED]) * Player_OverclockScale(player);
	player.attackCooldown = ATTACK_INTERVAL_SECONDS / rate;
}

//	プレイヤーがダメージを受けるときの処理。
void Player_TakeDamage(Player& player, int damage)
{
	if (player.damageCooldown > 0.0f) return;

	// 防御力バフで軽くなる。ただし最低1は通る。
	const float scaled = damage * Buff_DamageTakenScale(player.buffLevel[BUFF_DEFENSE]);
	const int taken = scaled < 1.0f ? 1 : static_cast<int>(scaled + 0.5f);
	player.hp -= taken;
	if (player.hp < 0) player.hp = 0;
	player.damageCooldown = DAMAGE_IMMUNITY_SECONDS;
}

bool Player_IsInAttackArc(const Player& player, GSvector2 target, float radius)
{
	const float dx = target.x - player.position.x;
	const float dy = target.y - player.position.y;
	const float distance = std::sqrt(dx * dx + dy * dy);
	if (distance > PLAYER_ATTACK_RANGE + radius) return false;
	// すぐそばにいる敵は、向きに関係なく当たる。
	if (distance <= PLAYER_COLLISION_RADIUS + radius) return true;

	const float cosine = (dx * player.facing.x + dy * player.facing.y) / distance;
	const float halfArc = PLAYER_ATTACK_ARC_DEGREES * 0.5f * 3.14159265f / 180.0f;
	return cosine >= std::cos(halfArc);
}

void Player_Heal(Player& player, int amount)
{
	if (amount <= 0 || player.hp <= 0) return;
	player.hp += amount;
	if (player.hp > player.stats.maxHp) player.hp = player.stats.maxHp;
}

//	プレイヤーを描画する。オーバークロック中はオレンジ、デバフ中は紫、被弾中は赤く光る。
void Player_Draw(const Player& player)
{
	const GScolor glow = { 0.18f, 0.82f, 1.0f, 0.24f };
	const GScolor overclockGlow = { 1.0f, 0.62f, 0.18f, 0.40f };
	const GScolor debuffGlow = { 0.55f, 0.35f, 0.75f, 0.35f };
	const GScolor hurt = { 1.0f, 0.38f, 0.40f, 1.0f };
	const GScolor* body = player.damageCooldown > 0.0f ? &hurt : &COLOR_CYAN;
	const GSvector2 position = player.position;
	const GScolor* aura = &glow;
	if (player.overclockSeconds > 0.0f) aura = &overclockGlow;
	else if (player.debuffSeconds > 0.0f) aura = &debuffGlow;
	gsDrawCircle2D(&position, 0.0f, 360.0f, 19.0f, 0.0f, 24.0f, aura);
	Ui_Rect(position.x - 11.0f, position.y - 11.0f, 22.0f, 22.0f, body);
	Ui_Rect(position.x - 5.0f, position.y - 5.0f, 10.0f, 10.0f, &COLOR_PANEL);
	Ui_Rect(position.x - 2.0f, position.y - 2.0f, 4.0f, 4.0f, &COLOR_WHITE);

	// 向いている方向の目印
	const GSvector2 tip = { position.x + player.facing.x * 24.0f, position.y + player.facing.y * 24.0f };
	gsDrawCircle2D(&tip, 0.0f, 360.0f, 3.5f, 0.0f, 12.0f, &COLOR_WHITE);
}
