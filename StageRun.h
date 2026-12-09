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
	StageWave endlessWave;      // エンドレスモードの現在ウェーブ（動的生成）
	int coreHp;
	int coreMaxHp;
	int score;                  // エンドレスモードのスコア
	int bestScore;              // 開始時の自己ベスト（HUD表示用）
	int kills;                  // 敵の撃破数
	float elapsedSeconds;       // 実プレイ経過時間
	size_t waveIndex;
	size_t spawnIndex;
	float spawnTimer;
	GSvector2 attackFrom;       // 直近の前方攻撃を振った位置
	GSvector2 attackDirection;  // そのときの向き（長さ1）
	float attackEffectSeconds;
	float coreHitSeconds;
	float clearPickupSeconds;
	float noticeSeconds;        // ウェーブクリア・強襲報酬などの通知残り時間
	char noticeText[96];
};

void StageRun_Begin(StageRun& run, const StageDefinition& definition, PlayerStats stats, bool endless, int bestScore = 0);
void StageRun_Resize(StageRun& run, int width, int height);
StageResult StageRun_Update(StageRun& run, float deltaSeconds);
void StageRun_Draw(const StageRun& run, const char* stageName);

#endif
