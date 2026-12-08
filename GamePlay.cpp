#include "GamePlay.h"
#include "ui.h"
#include "StageRun.h"

static StageRun stageRun;
static int stageWidth = SCREEN_WIDTH;
static int stageHeight = SCREEN_HEIGHT;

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
	const StageDefinition* definition = Stage_GetDefinition(data->selectedStage);
	if (definition == nullptr) return false;

	const PlayerStats stats = Player_MakeStats(data->upgradeLevel[UPGRADE_HP],
		data->upgradeLevel[UPGRADE_SPEED], data->upgradeLevel[UPGRADE_ATTACK]);
	StageRun_Begin(stageRun, *definition, stats, data->endlessMode);
	StageRun_Resize(stageRun, stageWidth, stageHeight);
	return true;
}

SceneId GamePlay_Update(GameData* data, float deltaSeconds)
{
	if (Ui_IsBack() && stageRun.towers.phase != TowerBuildPhase::Placing)
	{
		return SCENE_STAGE_SELECT;
	}

	switch (StageRun_Update(stageRun, deltaSeconds))
	{
	case StageResult::Clear:
		data->stageCleared[data->selectedStage] = 1;
		return SCENE_GAME_CLEAR;
	case StageResult::Defeat:
		return SCENE_GAME_OVER;
	case StageResult::Playing:
		break;
	}
	return SCENE_GAME_PLAY;
}

void GamePlay_Draw(const GameData* data)
{
	StageRun_Draw(stageRun, data->endlessMode ? "エンドレスモード" : Stage_GetName(data->selectedStage));
}
