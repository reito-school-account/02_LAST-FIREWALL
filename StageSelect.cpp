#include "StageSelect.h"
#include "ui.h"
#include "StageDefinition.h"
#include <GSgraphics_util.h>
#include <stdio.h>

static int cursor = 0;

static int IsStageUnlocked(const GameData* data, int stage)
{
	if (stage == 0)
	{
		return 1;
	}
	return data->stageCleared[stage - 1];
}

SceneId StageSelect_Update(GameData* data)
{
	cursor = Ui_MoveCursor(cursor, STAGE_COUNT, GKEY_LEFT, GKEY_RIGHT);

	if (Ui_IsBack())
	{
		return SCENE_LOBBY;
	}
	if (Ui_IsDecide() && IsStageUnlocked(data, cursor) && Stage_GetDefinition(cursor) != nullptr)
	{
		data->selectedStage = cursor;
		return SCENE_GAME_PLAY;
	}
	return SCENE_STAGE_SELECT;
}

static void DrawStageNode(const GameData* data, int stage, float x, float y)
{
	GSvector2 center = { x, y };
	char number[8];
	int unlocked = IsStageUnlocked(data, stage);
	const bool available = Stage_GetDefinition(stage) != nullptr;
	const bool playable = available && unlocked;

	if (stage == cursor)
	{
		gsDrawCircle2D(&center, 0.0f, 360.0f, 58.0f, 50.0f, 32.0f, &COLOR_WHITE);
	}
	gsDrawCircle2D(&center, 0.0f, 360.0f, 44.0f, 0.0f, 32.0f,
		playable ? &COLOR_SELECT : &COLOR_PANEL);

	snprintf(number, sizeof(number), "%d", stage + 1);
	Ui_CenterText(x, y - 18.0f, 36, number, playable ? &COLOR_WHITE : &COLOR_GRAY);


	if (data->stageCleared[stage])
	{
		Ui_CenterText(x, y + 68.0f, 20, "CLEAR", &COLOR_CYAN);
	}
	else if (!available)
	{
		Ui_CenterText(x, y + 68.0f, 20, "未実装", &COLOR_GRAY);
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

	Ui_CenterText(SCREEN_WIDTH / 2.0f, 460.0f, 36, Stage_GetName(cursor), &COLOR_WHITE);
	const char* description = "この区画は開発中です";
	if (Stage_GetDefinition(cursor) != nullptr)
	{
		description = IsStageUnlocked(data, cursor) ? "Enterで出撃" : "前の区画をクリアすると解放";
	}
	Ui_CenterText(SCREEN_WIDTH / 2.0f, 520.0f, 24, description, &COLOR_GRAY);
	Ui_Guide("←→：選択　Enter：出撃　ESC：ロビーへ");
}
