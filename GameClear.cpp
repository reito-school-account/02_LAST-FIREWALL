#include "GameClear.h"
#include "ui.h"
#include <stdio.h>

//クリア画面：決定でロビーへ戻る。
SceneId GameClear_Update(GameData* data)
{
	if (Ui_IsDecide())
	{
		return SCENE_LOBBY;
	}
	return SCENE_GAME_CLEAR;
}

//描画関数
void GameClear_Draw(const GameData* data)
{
	char text[64];

	Ui_CenterText(SCREEN_WIDTH / 2.0f, 200.0f, 72, "STAGE CLEAR", &COLOR_CYAN);
	snprintf(text, sizeof(text), "ステージ %d を守りきりました", data->selectedStage + 1);
	Ui_CenterText(SCREEN_WIDTH / 2.0f, 360.0f, 32, text, &COLOR_WHITE);
	Ui_Guide("Enter：ロビーへ");
}
