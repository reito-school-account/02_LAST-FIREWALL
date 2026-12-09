#include "GamePlay.h"
#include "ui.h"
#include "StageRun.h"

static StageRun stageRun;
static int stageWidth = SCREEN_WIDTH;
static int stageHeight = SCREEN_HEIGHT;

static const StageDefinition* EndlessStageDefinition()
{
	static StageDefinition endlessDef;
	endlessDef.arena = { 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT };
	endlessDef.core = { SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f };
	endlessDef.playerSpawn = { 600, 405 };
	endlessDef.coreHp = 120;
	return &endlessDef;
}

static void RecordEndlessResult(GameData* data)
{
	const int reachedWave = static_cast<int>(stageRun.waveIndex + 1);
	data->lastEndlessScore = stageRun.score;
	data->lastEndlessWave = reachedWave;
	data->lastEndlessKills = stageRun.kills;
	data->lastEndlessSeconds = stageRun.elapsedSeconds;
	data->endlessNewRecord = stageRun.score > data->endlessBestScore;

	bool updated = false;
	if (stageRun.score > data->endlessBestScore)
	{
		data->endlessBestScore = stageRun.score;
		updated = true;
	}
	if (reachedWave > data->endlessBestWave)
	{
		data->endlessBestWave = reachedWave;
		updated = true;
	}
	if (updated)
	{
		Scene_SaveEndlessRecord(data);
	}
}

void GamePlay_Resize(int width, int height)
{
	stageWidth = width;
	stageHeight = height;
	if (stageRun.definition != nullptr)
	{
		StageRun_Resize(stageRun, width, height);
	}
}

bool GamePlay_Enter(const GameData* data)
{
	if (data->endlessMode && !data->stageCleared[0]) return false;
	const StageDefinition* definition = data->endlessMode
		? EndlessStageDefinition()
		: Stage_Load(data->selectedStage);
	if (definition == nullptr) return false;

	const PlayerStats stats = Player_MakeStats(data->upgradeLevel[UPGRADE_HP],
		data->upgradeLevel[UPGRADE_SPEED], data->upgradeLevel[UPGRADE_ATTACK]);
	StageRun_Begin(stageRun, *definition, stats, data->endlessMode, data->endlessBestScore);
	StageRun_Resize(stageRun, stageWidth, stageHeight);
	return true;
}

SceneId GamePlay_Update(GameData* data, float deltaSeconds)
{
	if (Ui_IsBack() && stageRun.levelUp.phase != LevelUpPhase::Placing)
	{
		return SCENE_STAGE_SELECT;
	}

	switch (StageRun_Update(stageRun, deltaSeconds))
	{
	case StageResult::Clear:
		data->stageCleared[data->selectedStage] = 1;
		return SCENE_GAME_CLEAR;
	case StageResult::Defeat:
		if (data->endlessMode)
		{
			RecordEndlessResult(data);
		}
		return SCENE_GAME_OVER;
	case StageResult::Playing:
		break;
	}
	return SCENE_GAME_PLAY;
}

void GamePlay_Draw(const GameData* data)
{
	StageRun_Draw(stageRun, data->endlessMode ? "スコアアタックモード" : Stage_GetName(data->selectedStage));
}
