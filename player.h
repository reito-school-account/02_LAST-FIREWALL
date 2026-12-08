#ifndef PLAYER_H_
#define PLAYER_H_

#include <gslib.h>

extern const char PLAYER_NAME[];
extern const float PLAYER_ATTACK_RANGE;
extern const float PLAYER_COLLISION_RADIUS;
extern const int PLAYER_EXP_PER_KILL;
extern const int PLAYER_EXP_PER_LEVEL;
extern const float PLAYER_EXP_PICKUP_RADIUS;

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
	int experience;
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
