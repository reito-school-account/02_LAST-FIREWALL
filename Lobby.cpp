#include "Lobby.h"
#include "ui.h"
#include <stdio.h>

#define LOBBY_ITEM_COUNT 3

static const char* const LOBBY_ITEMS[LOBBY_ITEM_COUNT] =
{
	"ステージ選択",
	"キャラ強化",
	"タイトルへ戻る"
};

static int cursor = 0;  //選んでいる項目

//ロビー画面：行き先を選ぶ。
SceneId Lobby_Update(GameData* data)
{
	cursor = Ui_MoveCursor(cursor, LOBBY_ITEM_COUNT, GKEY_UP, GKEY_DOWN);

	if (Ui_IsBack())
	{
		return SCENE_TITLE;
	}
	if (Ui_IsDecide())
	{
		if (cursor == 0) return SCENE_STAGE_SELECT;
		if (cursor == 1) return SCENE_CHARACTER_TUNING;
		return SCENE_TITLE;
	}
	return SCENE_LOBBY;
}

//描画関数
void Lobby_Draw(const GameData* data)
{
	char text[64];
	int i;

	Ui_CenterText(SCREEN_WIDTH / 2.0f, 80.0f, 48, "ロビー", &COLOR_CYAN);

	snprintf(text, sizeof(text), "所持コイン：%d", data->coin);
	Ui_Text(1000.0f, 30.0f, 24, text, &COLOR_WHITE);

	for (i = 0; i < LOBBY_ITEM_COUNT; i++)
	{
		Ui_Button(240.0f + i * 80.0f, LOBBY_ITEMS[i], i == cursor);
	}
	Ui_Guide("↑↓：選択　Enter：決定　ESC：タイトルへ");
}
