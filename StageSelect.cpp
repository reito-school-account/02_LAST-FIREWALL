#include "StageSelect.h"
#include "ui.h"
#include <GSgraphics_util.h>
#include <stdio.h>

//ステージ選択画面
static const char* const STAGE_NAMES[STAGE_COUNT] =
{
	//ステージ名
	"BIOS廃棄区画",
	"メモリ迷宮",
	"ルーター回廊",
	"冷却炉ネットワーク",
	"クラウド要塞",
	"コア侵食領域"
};

static int cursor = 0;

//そのステージに出撃できるなら1を返す。stage は0から数える。
static int IsStageUnlocked(const GameData* data, int stage)
{
	if (stage == 0)
	{
		return 1;
	}
	return data->stageCleared[stage - 1];
}

//ステージ選択画面：左右で選び、解放済みなら出撃する。
SceneId StageSelect_Update(GameData* data)
{
	cursor = Ui_MoveCursor(cursor, STAGE_COUNT, GKEY_LEFT, GKEY_RIGHT);

	if (Ui_IsBack())
	{
		return SCENE_LOBBY;
	}
	if (Ui_IsDecide() && IsStageUnlocked(data, cursor))
	{
		data->selectedStage = cursor;
		return SCENE_GAME_PLAY;
	}
	return SCENE_STAGE_SELECT;
}

//丸いステージを1つ描く。
static void DrawStageNode(const GameData* data, int stage, float x, float y)
{
	GSvector2 center = { x, y };
	char number[8];
	int unlocked = IsStageUnlocked(data, stage);

	if (stage == cursor)
	{
		gsDrawCircle2D(&center, 0.0f, 360.0f, 58.0f, 50.0f, 32.0f, &COLOR_WHITE);
	}
	gsDrawCircle2D(&center, 0.0f, 360.0f, 44.0f, 0.0f, 32.0f,
		unlocked ? &COLOR_SELECT : &COLOR_PANEL);

	snprintf(number, sizeof(number), "%d", stage + 1);
	Ui_CenterText(x, y - 18.0f, 36, number, unlocked ? &COLOR_WHITE : &COLOR_GRAY);

	if (data->stageCleared[stage])
	{
		Ui_CenterText(x, y + 68.0f, 20, "CLEAR", &COLOR_CYAN);
	}
	else if (!unlocked)
	{
		Ui_CenterText(x, y + 68.0f, 20, "LOCK", &COLOR_GRAY);
	}
}

void StageSelect_Draw(const GameData* data)
{
	const float y = 300.0f;
	int i;

	Ui_CenterText(SCREEN_WIDTH / 2.0f, 80.0f, 48, "ステージ選択", &COLOR_CYAN);

	Ui_Rect(140.0f, y - 3.0f, 200.0f * (STAGE_COUNT - 1), 6.0f, &COLOR_PANEL);
	for (i = 0; i < STAGE_COUNT; i++)
	{
		DrawStageNode(data, i, 140.0f + i * 200.0f, y);
	}

	Ui_CenterText(SCREEN_WIDTH / 2.0f, 460.0f, 36, STAGE_NAMES[cursor], &COLOR_WHITE);
	Ui_CenterText(SCREEN_WIDTH / 2.0f, 520.0f, 24,
		IsStageUnlocked(data, cursor) ? "Enterで出撃" : "前の区画をクリアすると解放",
		&COLOR_GRAY);
	Ui_Guide("←→：選択　Enter：出撃　ESC：ロビーへ");
}
