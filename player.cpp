#include "player.h"

#include "ui.h"
#include <GSgraphics_util.h>
#include <cmath>

namespace
{
	constexpr float PLAYER_RADIUS = 12.0f;

	float ClampPosition(float value, float low, float high)
	{
		if (value < low) return low;
		if (value > high) return high;
		return value;
	}
}

PlayerStats Player_MakeStats(int hpLevel, int speedLevel, int attackLevel)
{
	return { 100 + hpLevel * 15, 235.0f + speedLevel * 18.0f, 12 + attackLevel * 3 };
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
	if (length == 0.0f) return;

	const float travel = player.stats.moveSpeed * deltaSeconds / length;
	player.position.x = ClampPosition(player.position.x + dx * travel,
		bounds.left + PLAYER_RADIUS, bounds.right - PLAYER_RADIUS);
	player.position.y = ClampPosition(player.position.y + dy * travel,
		bounds.top + PLAYER_RADIUS, bounds.bottom - PLAYER_RADIUS);
}

bool Player_WantsToAttack(const Player& player)
{
	return player.attackCooldown <= 0.0f && (gsGetKeyState(GKEY_SPACE) || gsGetKeyState(GKEY_Z));
}

void Player_OnAttack(Player& player)
{
	player.attackCooldown = 0.24f;
}

void Player_TakeDamage(Player& player, int damage)
{
	if (player.damageCooldown > 0.0f) return;

	player.hp -= damage;
	if (player.hp < 0) player.hp = 0;
	player.damageCooldown = 0.65f;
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
