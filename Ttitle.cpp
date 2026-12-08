#include "Ttitle.h"
#include "ui.h"
#include "font.h"

SceneId Title_Update(GameData* data)
{
	if (Ui_IsDecide())
	{
		return SCENE_LOBBY;
	}
	if (Ui_IsBack())
	{
		return SCENE_QUIT;
	}
	return SCENE_TITLE;
}

void Title_Draw(const GameData* data)
{
	Ui_CenterTextWithFont(SCREEN_WIDTH / 2.0f, 220.0f, 80, "LAST FIREWALL", &COLOR_CYAN, Font_GetTitleFamily());
	Ui_CenterText(SCREEN_WIDTH / 2.0f, 440.0f, 32, "キーを押してスタート", &COLOR_WHITE);
	Ui_Guide("Enter・スペースキー：決定　ESC：終了");
}
