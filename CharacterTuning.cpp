#include "CharacterTuning.h"
#include "ui.h"
#include "player.h"
#include <stdio.h>

static const char* const UPGRADE_NAMES[UPGRADE_COUNT] =
{
	"最大HP",
	"移動速度",
	"攻撃力"
};

static int cursor = 0;
static int showMessage = 0;

SceneId CharacterTuning_Update(GameData* data)
{
	int previousCursor = cursor;

	cursor = Ui_MoveCursor(cursor, UPGRADE_COUNT, GKEY_UP, GKEY_DOWN);
	if (cursor != previousCursor)
	{
		showMessage = 0;
	}

	if (Ui_IsBack())
	{
		showMessage = 0;
		return SCENE_LOBBY;
	}
	if (Ui_IsDecide())
	{
		showMessage = 1;
	}
	return SCENE_CHARACTER_TUNING;
}

void CharacterTuning_Draw(const GameData* data)
{
	char text[64];
	int i;

	snprintf(text, sizeof(text), "%sの強化", PLAYER_NAME);
	Ui_CenterText(SCREEN_WIDTH / 2.0f, 80.0f, 48, text, &COLOR_CYAN);

	snprintf(text, sizeof(text), "所持コイン：%d", data->coin);
	Ui_Text(1000.0f, 30.0f, 24, text, &COLOR_WHITE);

	for (i = 0; i < UPGRADE_COUNT; i++)
	{
		snprintf(text, sizeof(text), "%s　Lv %d", UPGRADE_NAMES[i], data->upgradeLevel[i]);
		Ui_Button(240.0f + i * 80.0f, text, i == cursor);
	}
	if (showMessage)
	{
		Ui_CenterText(SCREEN_WIDTH / 2.0f, 520.0f, 24, "購入はまだ作っていません", &COLOR_WHITE);
	}
	Ui_Guide("↑↓：選択　Enter：購入　ESC：ロビーへ");
}
