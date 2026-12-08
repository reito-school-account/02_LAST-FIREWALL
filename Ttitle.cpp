#include "Ttitle.h"
#include "ui.h"

//タイトル画面：決定でロビーへ、ESCで終了。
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

//描画関数
void Title_Draw(const GameData* data)
{
	Ui_CenterText(SCREEN_WIDTH / 2.0f, 220.0f, 80, "LAST FIREWALL", &COLOR_CYAN);
	Ui_CenterText(SCREEN_WIDTH / 2.0f, 440.0f, 32, "キーを押してスタート", &COLOR_WHITE);
	Ui_Guide("Enter・スペースキー：決定　ESC：終了");
}
