#ifndef STAGE_DEFINITION_H_
#define STAGE_DEFINITION_H_

#include <gslib.h>
#include <vector>

enum class EnemyKind
{
	Virus,
	Runner,
	Brute
};

struct StageWave
{
	std::vector<EnemyKind> spawns;
	float spawnInterval;
	float preparationSeconds;
};

struct StageDefinition
{
	GSrect arena;
	GSvector2 core;
	GSvector2 playerSpawn;
	int coreHp;
	std::vector<StageWave> waves;
};

const char* Stage_GetName(int stageIndex);
bool Stage_IsAvailable(int stageIndex);
// CSVを読み直して返す。読めなければ nullptr。
const StageDefinition* Stage_Load(int stageIndex);

#endif
