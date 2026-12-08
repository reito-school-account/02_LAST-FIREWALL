#ifndef STAGE_RUN_H_
#define STAGE_RUN_H_

#include "StageDefinition.h"
#include "TowerManager.h"
#include "player.h"
#include <vector>

enum class StageResult
{
	Playing,
	Clear,
	Defeat
};

struct StageEnemy
{
	GSvector2 position;
	EnemyKind kind;
	int hp;
};

struct StageRelay
{
	GSvector2 position;
	float activeSeconds;
	float cooldownSeconds;
};

struct StageRun
{
	const StageDefinition* definition;
	bool endless;
	GSrect arena;
	GSvector2 core;
	Player player;
	TowerManager towers;
	std::vector<StageEnemy> enemies;
	std::vector<GSvector2> experienceDrops;
	std::vector<StageRelay> relays;
	int coreHp;
	size_t waveIndex;
	size_t spawnIndex;
	float spawnTimer;
	GSvector2 attackFrom;
	GSvector2 attackTo;
	float attackEffectSeconds;
	float coreHitSeconds;
	float clearPickupSeconds;
};

void StageRun_Begin(StageRun& run, const StageDefinition& definition, PlayerStats stats, bool endless);
void StageRun_Resize(StageRun& run, int width, int height);
StageResult StageRun_Update(StageRun& run, float deltaSeconds);
void StageRun_Draw(const StageRun& run, const char* stageName);

#endif
