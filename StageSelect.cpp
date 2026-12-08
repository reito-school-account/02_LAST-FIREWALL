#include "StageSelect.h"
#include "ui.h"
#include "StageDefinition.h"
#include <GSgraphics_util.h>
#include <stdio.h>

static constexpr int ENDLESS_ENTRY = STAGE_COUNT;
static constexpr int ENTRY_COUNT = STAGE_COUNT + 1;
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
	cursor = Ui_MoveCursor(cursor, ENTRY_COUNT, GKEY_LEFT, GKEY_RIGHT);

	if (Ui_IsBack())
	{
		return SCENE_LOBBY;
	}
	if (!Ui_IsDecide()) return SCENE_STAGE_SELECT;

	if (cursor == ENDLESS_ENTRY)
	{
		if (!data->stageCleared[0]) return SCENE_STAGE_SELECT;
		data->selectedStage = 0;
		data->endlessMode = true;
		return SCENE_GAME_PLAY;
	}

	if (IsStageUnlocked(data, cursor) && Stage_GetDefinition(cursor) != nullptr)
	{
		data->selectedStage = cursor;
		data->endlessMode = false;
		return SCENE_GAME_PLAY;
	}
	return SCENE_STAGE_SELECT;
}

static void DrawNode(int entry, float x, float y, const char* label, bool unlocked)
{
	GSvector2 center = { x, y };

	if (entry == cursor)
	{
		gsDrawCircle2D(&center, 0.0f, 360.0f, 58.0f, 50.0f, 32.0f, &COLOR_WHITE);
	}
	gsDrawCircle2D(&center, 0.0f, 360.0f, 44.0f, 0.0f, 32.0f,
		unlocked ? &COLOR_SELECT : &COLOR_PANEL);
	Ui_CenterText(x, y - 18.0f, 36, label, unlocked ? &COLOR_WHITE : &COLOR_GRAY);
}

static void DrawStageNode(const GameData* data, int stage, float x, float y)
{
	char number[8];
	const bool unlocked = IsStageUnlocked(data, stage) != 0;
	const bool available = Stage_GetDefinition(stage) != nullptr;
	snprintf(number, sizeof(number), "%d", stage + 1);
	DrawNode(stage, x, y, number, available && unlocked);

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
	const float firstX = 108.0f;
	const float lastX = 840.0f;
	const float spacing = (lastX - firstX) / (STAGE_COUNT - 1);
	const bool endlessUnlocked = data->stageCleared[0] != 0;

	Ui_CenterText(SCREEN_WIDTH / 2.0f, 80.0f, 48, "ステージ選択", &COLOR_CYAN);

	Ui_Rect(firstX, y - 3.0f, lastX - firstX, 6.0f, &COLOR_PANEL);
	for (int i = 0; i < STAGE_COUNT; i++)
	{
		DrawStageNode(data, i, firstX + spacing * i, y);
	}
	const float modeX = 946.0f;
	const float modeWidth = 274.0f;
	const float modeCenter = modeX + modeWidth / 2.0f;
	const bool endlessSelected = cursor == ENDLESS_ENTRY;
	if (endlessSelected)
	{
		Ui_Rect(modeX - 3.0f, y - 59.0f, modeWidth + 6.0f, 118.0f, &COLOR_WHITE);
	}
	Ui_Rect(modeX, y - 56.0f, modeWidth, 112.0f,
		endlessUnlocked && endlessSelected ? &COLOR_SELECT : &COLOR_PANEL);
	Ui_CenterText(modeCenter, y - 32.0f, 25, "エンドレスモード",
		endlessUnlocked ? &COLOR_WHITE : &COLOR_GRAY);
	Ui_CenterText(modeCenter, y + 11.0f, 18, endlessUnlocked ? "∞ WAVE" : "LOCK",
		endlessUnlocked ? &COLOR_CYAN : &COLOR_GRAY);

	if (endlessSelected)
	{
		Ui_CenterText(SCREEN_WIDTH / 2.0f, 460.0f, 36, "エンドレスモード", &COLOR_WHITE);
		const char* description = endlessUnlocked ? "続くウェーブから中央コアを守る" : "「BIOS GATE」をクリアすると解放";
		Ui_CenterText(SCREEN_WIDTH / 2.0f, 520.0f, 24, description, &COLOR_GRAY);
		Ui_Guide(endlessUnlocked ? "←→：選択　Enter：出撃　ESC：ロビーへ" : "←→：選択　ESC：ロビーへ");
		return;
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
