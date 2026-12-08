#include "scene.h"
#include "Ttitle.h"
#include "Lobby.h"
#include "StageSelect.h"
#include "CharacterTuning.h"
#include "GamePlay.h"
#include "GameClear.h"
#include "GameOver.h"

//ゲーム開始時の状態にする。
void Scene_Initialize(GameData* data)
{
	int i;

	data->scene = SCENE_TITLE;
	data->coin = 0;
	data->selectedStage = 0;
	for (i = 0; i < STAGE_COUNT; i++)
	{
		data->stageCleared[i] = 0;
	}
	for (i = 0; i < UPGRADE_COUNT; i++)
	{
		data->upgradeLevel[i] = 0;
	}
}

//今の画面を更新し、返ってきた画面へ切り替える。
void Scene_Update(GameData* data)
{
	SceneId nextScene = data->scene;

	switch (data->scene)
	{
	case SCENE_TITLE:            nextScene = Title_Update(data);           break;
	case SCENE_LOBBY:            nextScene = Lobby_Update(data);           break;
	case SCENE_STAGE_SELECT:     nextScene = StageSelect_Update(data);     break;
	case SCENE_CHARACTER_TUNING: nextScene = CharacterTuning_Update(data); break;
	case SCENE_GAME_PLAY:        nextScene = GamePlay_Update(data);        break;
	case SCENE_GAME_CLEAR:       nextScene = GameClear_Update(data);       break;
	case SCENE_GAME_OVER:        nextScene = GameOver_Update(data);        break;
	default:                                                               break;
	}

	data->scene = nextScene;
}

//今の画面を描画する。
void Scene_Draw(const GameData* data)
{
	switch (data->scene)
	{
	case SCENE_TITLE:            Title_Draw(data);           break;
	case SCENE_LOBBY:            Lobby_Draw(data);           break;
	case SCENE_STAGE_SELECT:     StageSelect_Draw(data);     break;
	case SCENE_CHARACTER_TUNING: CharacterTuning_Draw(data); break;
	case SCENE_GAME_PLAY:        GamePlay_Draw(data);        break;
	case SCENE_GAME_CLEAR:       GameClear_Draw(data);       break;
	case SCENE_GAME_OVER:        GameOver_Draw(data);        break;
	default:                                                 break;
	}
}
