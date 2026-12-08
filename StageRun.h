#ifndef STAGE_RUN_H_
#define STAGE_RUN_H_

#include "StageDefinition.h"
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
	GSrect arena;
	GSvector2 core;
	Player player;
	std::vector<StageEnemy> enemies;
	std::vector<StageRelay> relays;
	int coreHp;
	size_t waveIndex;
	size_t spawnIndex;
	float spawnTimer;
	GSvector2 attackFrom;
	GSvector2 attackTo;
	float attackEffectSeconds;
	float coreHitSeconds;
};

void StageRun_Begin(StageRun& run, const StageDefinition& definition, PlayerStats stats);
void StageRun_Resize(StageRun& run, int width, int height);
StageResult StageRun_Update(StageRun& run, float deltaSeconds);
void StageRun_Draw(const StageRun& run, const char* stageName);

#endif
