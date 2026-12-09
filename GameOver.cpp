#include "GameOver.h"
#include "ui.h"
#include <cstdio>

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
	if (data->endlessMode)
	{
		const GScolor recordColor = { 1.0f, 0.72f, 0.24f, 1.0f };
		const int totalSec = static_cast<int>(data->lastEndlessSeconds);
		char text[96];

		Ui_CenterText(SCREEN_WIDTH / 2.0f, 100.0f, 56, "SCORE ATTACK RESULT", &COLOR_CYAN);

		std::snprintf(text, sizeof(text), "SCORE  %d", data->lastEndlessScore);
		Ui_CenterText(SCREEN_WIDTH / 2.0f, 196.0f, 44, text,
			data->endlessNewRecord ? &recordColor : &COLOR_WHITE);

		if (data->endlessNewRecord)
		{
			Ui_CenterText(SCREEN_WIDTH / 2.0f, 250.0f, 24, "NEW RECORD!", &recordColor);
		}

		std::snprintf(text, sizeof(text), "到達 WAVE %d　　撃破 %d 体　　生存 %02d:%02d",
			data->lastEndlessWave, data->lastEndlessKills, totalSec / 60, totalSec % 60);
		Ui_CenterText(SCREEN_WIDTH / 2.0f, 298.0f, 26, text, &COLOR_WHITE);

		std::snprintf(text, sizeof(text), "BEST SCORE  %d　　最高 WAVE %d",
			data->endlessBestScore, data->endlessBestWave);
		Ui_CenterText(SCREEN_WIDTH / 2.0f, 344.0f, 22, text, &COLOR_GRAY);

		Ui_Button(430.0f, "もう一度挑戦", cursor == 0);
		Ui_Button(510.0f, "ロビーへ戻る", cursor == 1);
		Ui_Guide("↑↓：選択　Enter：決定");
		return;
	}

	Ui_CenterText(SCREEN_WIDTH / 2.0f, 200.0f, 72, "GAME OVER", &COLOR_WHITE);
	Ui_Button(360.0f, "もう一度挑戦", cursor == 0);
	Ui_Button(440.0f, "ロビーへ戻る", cursor == 1);
	Ui_Guide("↑↓：選択　Enter：決定");
}
