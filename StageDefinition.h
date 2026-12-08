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

struct StageWave
{
	const EnemyKind* spawns;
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
	const GSvector2* relayPositions;
	size_t relayCount;
	const StageWave* waves;
	size_t waveCount;
};

const char* Stage_GetName(int stageIndex);
const StageDefinition* Stage_GetDefinition(int stageIndex);

#endif
