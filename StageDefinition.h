#ifndef STAGE_DEFINITION_H_
#define STAGE_DEFINITION_H_

#include <gslib.h>
#include <stddef.h>

enum class EnemyKind
{
	Virus,
	Runner,
	Brute
};

struct StageLane
{
	// Points must be inside the arena. Each track segment follows a horizontal or vertical line.
	// The final segment connects the last point to the core.
	const GSvector2* points;
	size_t pointCount;
	size_t relayPoint;
};

struct StageSpawn
{
	size_t lane;
	EnemyKind kind;
};

struct StageWave
{
	const StageSpawn* spawns;
	size_t spawnCount;
	float spawnInterval;
	float preparationSeconds;
};

struct StageDefinition
{
	GSrect arena;
	GSvector2 core;
	GSvector2 playerSpawn;
	int coreHp;
	const StageLane* lanes;
	size_t laneCount;
	const StageWave* waves;
	size_t waveCount;
};

const char* Stage_GetName(int stageIndex);
const StageDefinition* Stage_GetDefinition(int stageIndex);

#endif
