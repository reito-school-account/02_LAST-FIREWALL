#include "scene.h"
#include "Ttitle.h"
#include "Lobby.h"
#include "StageSelect.h"
#include "CharacterTuning.h"
#include "GamePlay.h"
#include "GameClear.h"
#include "GameOver.h"
#include "Log.h"

static const char* Scene_Name(SceneId scene)
{
	switch (scene)
	{
	case SCENE_TITLE:            return "Title";
	case SCENE_LOBBY:            return "Main Menu";
	case SCENE_STAGE_SELECT:     return "Stage Select";
	case SCENE_CHARACTER_TUNING: return "Character Tuning";
	case SCENE_GAME_PLAY:        return "Gameplay";
	case SCENE_GAME_CLEAR:       return "Game Clear";
	case SCENE_GAME_OVER:        return "Game Over";
	case SCENE_QUIT:             return "Quit";
	default:                     return "Unknown";
	}
}

void Scene_Initialize(GameData* data)
{
	int i;

	data->scene = SCENE_TITLE;
	data->coin = 0;
	data->selectedStage = 0;
	data->endlessMode = false;
	for (i = 0; i < STAGE_COUNT; i++)
	{
		data->stageCleared[i] = 0;
	}
	for (i = 0; i < UPGRADE_COUNT; i++)
	{
		data->upgradeLevel[i] = 0;
	}
}

void Scene_Update(GameData* data, float deltaSeconds)
{
	const SceneId currentScene = data->scene;
	SceneId nextScene = data->scene;

	switch (data->scene)
	{
	case SCENE_TITLE:            nextScene = Title_Update(data);           break;
	case SCENE_LOBBY:            nextScene = Lobby_Update(data);           break;
	case SCENE_STAGE_SELECT:     nextScene = StageSelect_Update(data, deltaSeconds); break;
	case SCENE_CHARACTER_TUNING: nextScene = CharacterTuning_Update(data); break;
	case SCENE_GAME_PLAY:        nextScene = GamePlay_Update(data, deltaSeconds); break;
	case SCENE_GAME_CLEAR:       nextScene = GameClear_Update(data);       break;
	case SCENE_GAME_OVER:        nextScene = GameOver_Update(data);        break;
	default:                                                               break;
	}

	if (nextScene == SCENE_GAME_PLAY && currentScene != SCENE_GAME_PLAY && !GamePlay_Enter(data))
	{
		nextScene = SCENE_STAGE_SELECT;
	}

	if (nextScene != currentScene)
	{
		Log_Info("Scene changed: %s -> %s.", Scene_Name(currentScene), Scene_Name(nextScene));
	}
	data->scene = nextScene;
}

void Scene_Draw(const GameData* data, int width, int height)
{
	switch (data->scene)
	{
	case SCENE_TITLE:            Title_Draw(data);           break;
	case SCENE_LOBBY:            Lobby_Draw(data);           break;
	case SCENE_STAGE_SELECT:     StageSelect_Draw(data, width, height); break;
	case SCENE_CHARACTER_TUNING: CharacterTuning_Draw(data); break;
	case SCENE_GAME_PLAY:        GamePlay_Draw(data);        break;
	case SCENE_GAME_CLEAR:       GameClear_Draw(data);       break;
	case SCENE_GAME_OVER:        GameOver_Draw(data);        break;
	default:                                                 break;
	}
}
