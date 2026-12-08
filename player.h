#ifndef PLAYER_H_
#define PLAYER_H_

#include <gslib.h>

struct PlayerStats
{
	int maxHp;
	float moveSpeed;
	int attackPower;
};

struct Player
{
	GSvector2 position;
	PlayerStats stats;
	int hp;
	float attackCooldown;
	float damageCooldown;
};

PlayerStats Player_MakeStats(int hpLevel, int speedLevel, int attackLevel);
void Player_Reset(Player& player, GSvector2 spawn, PlayerStats stats);
void Player_Update(Player& player, const GSrect& bounds, float deltaSeconds);
bool Player_WantsToAttack(const Player& player);
void Player_OnAttack(Player& player);
void Player_TakeDamage(Player& player, int damage);
void Player_Draw(const Player& player);

#endif
