#ifndef STAGE_RUN_H_
#define STAGE_RUN_H_

#include "StageDefinition.h"
#include "Enemy.h"
#include "LevelUp.h"
#include "Observer.h"
#include "player.h"
#include <vector>

enum class StageResult
{
	Playing,
	Clear,
	Defeat
};

struct StageRun
{
	const StageDefinition* definition;
	bool endless;
	GSrect arena;
	GSvector2 core;
	Player player;
	ObserverManager observers;
	LevelUp levelUp;
	std::vector<StageEnemy> enemies;
	std::vector<GSvector2> experienceDrops;
	int coreHp;
	int coreMaxHp;
	size_t waveIndex;
	size_t spawnIndex;
	float spawnTimer;
	GSvector2 attackFrom;       // 直近の前方攻撃を振った位置
	GSvector2 attackDirection;  // そのときの向き（長さ1）
	float attackEffectSeconds;
	float coreHitSeconds;
	float clearPickupSeconds;
};

void StageRun_Begin(StageRun& run, const StageDefinition& definition, PlayerStats stats, bool endless);
void StageRun_Resize(StageRun& run, int width, int height);
StageResult StageRun_Update(StageRun& run, float deltaSeconds);
void StageRun_Draw(const StageRun& run, const char* stageName);

#endif
