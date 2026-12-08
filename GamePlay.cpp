#include "GamePlay.h"
#include "ui.h"
#include <stdio.h>

//本編はまだ作っていない。画面移動を確認するため、CとOで結果画面へ移る。
SceneId GamePlay_Update(GameData* data)
{
	if (gsGetKeyTrigger(GKEY_C))
	{
		data->stageCleared[data->selectedStage] = 1;
		return SCENE_GAME_CLEAR;
	}
	if (gsGetKeyTrigger(GKEY_O))
	{
		return SCENE_GAME_OVER;
	}
	if (Ui_IsBack())
	{
		return SCENE_STAGE_SELECT;
	}
	return SCENE_GAME_PLAY;
}

void GamePlay_Draw(const GameData* data)
{
	char text[64];

	snprintf(text, sizeof(text), "ステージ %d", data->selectedStage + 1);
	Ui_CenterText(SCREEN_WIDTH / 2.0f, 80.0f, 48, text, &COLOR_CYAN);
	Ui_CenterText(SCREEN_WIDTH / 2.0f, 300.0f, 32, "製作中", &COLOR_WHITE);
	Ui_CenterText(SCREEN_WIDTH / 2.0f, 380.0f, 24, "確認用　C：クリア　O：ゲームオーバー", &COLOR_GRAY);
	Ui_Guide("ESC：ステージ選択へ");
}
