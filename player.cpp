#include "player.h"

#include "ui.h"
#include <GSgraphics_util.h>
#include <cmath>

const char PLAYER_NAME[] = "ディフェンダー";

// ディフェンダーの調整値。距離はピクセル、時間は秒。
const float PLAYER_ATTACK_RANGE = 220.0f;     // 自機から敵の中心までの攻撃射程
const float PLAYER_COLLISION_RADIUS = 12.0f;  // 敵との接触判定と画面端の余白に使う半径
const int PLAYER_EXP_PER_KILL = 10;           // 敵1体が落とす経験値
const int PLAYER_EXP_PER_LEVEL = 50;          // 1レベル上がるのに必要な経験値（1以上）
const float PLAYER_EXP_PICKUP_RADIUS = 26.0f; // 経験値を拾える距離

namespace
{
	// 強化Lv 0で出撃したときの初期性能
	constexpr int BASE_MAX_HP = 100;                    // 最大HP。出撃時は満タン
	constexpr float BASE_MOVE_SPEED = 235.0f;           // 移動速度（ピクセル/秒）
	constexpr int BASE_ATTACK_POWER = 12;               // 攻撃1回あたりのダメージ
	constexpr float ATTACK_INTERVAL_SECONDS = 0.24f;     // 攻撃してから次の攻撃までの時間
	constexpr float DAMAGE_IMMUNITY_SECONDS = 0.65f;     // 被弾してから次のダメージを受けるまでの時間

	// 対応する強化Lvが1上がるごとの加算値
	constexpr int MAX_HP_PER_UPGRADE = 15;              // 最大HPの増加量
	constexpr float MOVE_SPEED_PER_UPGRADE = 22.0f;     // 移動速度の増加量（ピクセル/秒）
	constexpr int ATTACK_POWER_PER_UPGRADE = 3;         // 攻撃1回あたりのダメージ増加量

	float ClampPosition(float value, float low, float high)
	{
		if (value < low) return low;
		if (value > high) return high;
		return value;
	}
}

PlayerStats Player_MakeStats(int hpLevel, int speedLevel, int attackLevel)
{
	return {
		BASE_MAX_HP + hpLevel * MAX_HP_PER_UPGRADE,
		BASE_MOVE_SPEED + speedLevel * MOVE_SPEED_PER_UPGRADE,
		BASE_ATTACK_POWER + attackLevel * ATTACK_POWER_PER_UPGRADE
	};
}

void Player_Reset(Player& player, GSvector2 spawn, PlayerStats stats)
{
	player = {};
	player.position = spawn;
	player.stats = stats;
	player.hp = stats.maxHp;
}

void Player_Update(Player& player, const GSrect& bounds, float deltaSeconds)
{
	player.attackCooldown -= deltaSeconds;
	player.damageCooldown -= deltaSeconds;

	const bool left = gsGetKeyState(GKEY_A) || gsGetKeyState(GKEY_LEFT);
	const bool right = gsGetKeyState(GKEY_D) || gsGetKeyState(GKEY_RIGHT);
	const bool up = gsGetKeyState(GKEY_W) || gsGetKeyState(GKEY_UP);
	const bool down = gsGetKeyState(GKEY_S) || gsGetKeyState(GKEY_DOWN);
	const float dx = static_cast<float>(right - left);
	const float dy = static_cast<float>(down - up);
	const float length = std::sqrt(dx * dx + dy * dy);

	const float travel = length > 0.0f ? player.stats.moveSpeed * deltaSeconds / length : 0.0f;
	const float insetX = std::fmin(PLAYER_COLLISION_RADIUS, (bounds.right - bounds.left) * 0.5f);
	const float insetY = std::fmin(PLAYER_COLLISION_RADIUS, (bounds.bottom - bounds.top) * 0.5f);
	player.position.x = ClampPosition(player.position.x + dx * travel,
		bounds.left + insetX, bounds.right - insetX);
	player.position.y = ClampPosition(player.position.y + dy * travel,
		bounds.top + insetY, bounds.bottom - insetY);
}

bool Player_WantsToAttack(const Player& player)
{
	return player.attackCooldown <= 0.0f && (gsGetKeyState(GKEY_SPACE) || gsGetKeyState(GKEY_Z));
}

void Player_OnAttack(Player& player)
{
	player.attackCooldown = ATTACK_INTERVAL_SECONDS;
}

void Player_TakeDamage(Player& player, int damage)
{
	if (player.damageCooldown > 0.0f) return;

	player.hp -= damage;
	if (player.hp < 0) player.hp = 0;
	player.damageCooldown = DAMAGE_IMMUNITY_SECONDS;
}

void Player_Draw(const Player& player)
{
	const GScolor glow = { 0.18f, 0.82f, 1.0f, 0.24f };
	const GScolor hurt = { 1.0f, 0.38f, 0.40f, 1.0f };
	const GScolor* body = player.damageCooldown > 0.0f ? &hurt : &COLOR_CYAN;
	const GSvector2 position = player.position;
	gsDrawCircle2D(&position, 0.0f, 360.0f, 19.0f, 0.0f, 24.0f, &glow);
	Ui_Rect(position.x - 11.0f, position.y - 11.0f, 22.0f, 22.0f, body);
	Ui_Rect(position.x - 5.0f, position.y - 5.0f, 10.0f, 10.0f, &COLOR_PANEL);
	Ui_Rect(position.x - 2.0f, position.y - 2.0f, 4.0f, 4.0f, &COLOR_WHITE);
}
