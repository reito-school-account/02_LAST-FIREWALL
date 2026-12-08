#include "GameOver.h"
#include "ui.h"

#define GAME_OVER_ITEM_COUNT 2

static int cursor = 0;

SceneId GameOver_Update(GameData* data)
{
	cursor = Ui_MoveCursor(cursor, GAME_OVER_ITEM_COUNT, GKEY_UP, GKEY_DOWN);

	if (Ui_IsDecide())
	{
		SceneId nextScene = (cursor == 0) ? SCENE_GAME_PLAY : SCENE_LOBBY;
		cursor = 0;
		return nextScene;
	}
	return SCENE_GAME_OVER;
}

void GameOver_Draw(const GameData* data)
{
	Ui_CenterText(SCREEN_WIDTH / 2.0f, 200.0f, 72, "GAME OVER", &COLOR_WHITE);
	Ui_Button(360.0f, "もう一度挑戦", cursor == 0);
	Ui_Button(440.0f, "ロビーへ戻る", cursor == 1);
	Ui_Guide("↑↓：選択　Enter：決定");
}
