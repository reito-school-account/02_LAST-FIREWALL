#include "StageSelect.h"
#include "ui.h"
#include "StageDefinition.h"
#include <GSgraphics_util.h>
#include <GL/gl.h>
#include <cmath>
#include <cstdio>

namespace
{
	// マップ上のステージ間隔とカメラの追従速度
	constexpr float STAGE_SPACING = 202.0f;
	constexpr float CAMERA_FOLLOW_SPEED = 11.0f;
	int mapCursor = 0;
	bool endlessFocused = false;
	float cameraY = 0.0f;

	bool IsEndlessUnlocked(const GameData* data)
	{
		return data->stageCleared[0] != 0;
	}

	bool CanDeploy(const GameData* data, int stage)
	{
		return Stage_IsAvailable(stage) && (stage == 0 || data->stageCleared[stage - 1] != 0);
	}

	float StageWorldY(int stage)
	{
		return -STAGE_SPACING * stage;
	}

	GSvector2 StagePosition(int stage, int width, float startY)
	{
		const float column = stage % 2 == 0 ? 0.35f : 0.65f;
		return { width * column, startY + StageWorldY(stage) };
	}

	void UpdateSelection(float deltaSeconds)
	{
		if (endlessFocused)
		{
			if (gsGetKeyTrigger(GKEY_LEFT)) endlessFocused = false;
		}
		else if (gsGetKeyTrigger(GKEY_RIGHT))
		{
			endlessFocused = true;
		}
		else if (gsGetKeyTrigger(GKEY_UP) && mapCursor < STAGE_COUNT - 1)
		{
			++mapCursor;
		}
		else if (gsGetKeyTrigger(GKEY_DOWN) && mapCursor > 0)
		{
			--mapCursor;
		}

		const float targetY = StageWorldY(mapCursor);
		const float distance = targetY - cameraY;
		cameraY = std::fabs(distance) < 0.5f ? targetY
			: cameraY + distance * (1.0f - std::exp(-CAMERA_FOLLOW_SPEED * deltaSeconds));
	}

	void DrawStageNode(const GameData* data, int stage, float x, float y, float scale)
	{
		const bool selected = !endlessFocused && stage == mapCursor;
		const bool playable = CanDeploy(data, stage);
		const GScolor& labelColor = selected || playable ? COLOR_WHITE : COLOR_GRAY;
		const GSvector2 center = { x, y };
		if (selected)
		{
			gsDrawCircle2D(&center, 0.0f, 360.0f, 54.0f * scale, 48.0f * scale, 32.0f, &COLOR_WHITE);
		}
		gsDrawCircle2D(&center, 0.0f, 360.0f, 42.0f * scale, 0.0f, 32.0f,
			playable ? &COLOR_SELECT : &COLOR_PANEL);

		char number[16];
		std::snprintf(number, sizeof(number), "%d", stage + 1);
		Ui_CenterText(x, y - 19.0f * scale, static_cast<int>(35.0f * scale) + 1, number, &labelColor);
		const float labelOffset = stage % 2 == 0 ? -168.0f : 168.0f;
		const float labelX = x + labelOffset * scale;
		Ui_CenterText(labelX, y - 27.0f * scale, static_cast<int>(26.0f * scale) + 1,
			Stage_GetName(stage), &labelColor);

		const char* status = nullptr;
		if (data->stageCleared[stage]) status = "CLEAR";
		else if (!Stage_IsAvailable(stage)) status = "開発中";
		else if (!playable) status = "前のステージクリアで解放";
		if (status != nullptr)
		{
			Ui_CenterText(labelX, y + 13.0f * scale, static_cast<int>(17.0f * scale) + 1,
				status, data->stageCleared[stage] ? &COLOR_CYAN : &COLOR_GRAY);
		}
	}

	void DrawStagePath(int width, int height, float startY, float scale)
	{
		glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT | GL_TRANSFORM_BIT);
		glDisable(GL_DEPTH_TEST);
		glDisable(GL_LIGHTING);
		glDisable(GL_TEXTURE_2D);
		glMatrixMode(GL_PROJECTION);
		glPushMatrix();
		glLoadIdentity();
		glOrtho(0, width, height, 0, -1, 1);
		glMatrixMode(GL_MODELVIEW);
		glPushMatrix();
		glLoadIdentity();

		glLineWidth(std::fmax(1.0f, 5.0f * scale));
		glColor4f(COLOR_PANEL.r, COLOR_PANEL.g, COLOR_PANEL.b, COLOR_PANEL.a);
		glBegin(GL_LINE_STRIP);
		for (int stage = 0; stage < STAGE_COUNT; ++stage)
		{
			const GSvector2 position = StagePosition(stage, width, startY);
			glVertex2f(position.x, position.y);
		}
		glEnd();

		glPopMatrix();
		glMatrixMode(GL_PROJECTION);
		glPopMatrix();
		glPopAttrib();
	}

	void DrawStageMap(const GameData* data, int width, int height, float scale)
	{
		const int headerHeight = static_cast<int>(103.0f * scale);
		// 選択中のステージを、下の操作ガイドやスコアアタックのカードより上に置くための余白。
		const int footerHeight = static_cast<int>(125.0f * scale);
		const int mapHeight = height - headerHeight - footerHeight;
		if (mapHeight <= 0) return;

		const float startY = headerHeight + mapHeight * 0.5f - cameraY;

		// 上部のタイトルに重ならないように上側だけを切り抜き、下側は画面の端まで描く。
		glPushAttrib(GL_SCISSOR_BIT | GL_ENABLE_BIT);
		glEnable(GL_SCISSOR_TEST);
		glScissor(0, 0, width, height - headerHeight);
		DrawStagePath(width, height, startY, scale);
		for (int stage = 0; stage < STAGE_COUNT; ++stage)
		{
			const GSvector2 position = StagePosition(stage, width, startY);
			if (position.y + 58.0f * scale < headerHeight ||
				position.y - 58.0f * scale > height) continue;
			DrawStageNode(data, stage, position.x, position.y, scale);
		}
		glPopAttrib();
	}

	void DrawEndlessCard(const GameData* data, int width, int height, float scale)
	{
		const bool unlocked = IsEndlessUnlocked(data);
		const float margin = 24.0f * scale;
		const float cardWidth = 310.0f * scale;
		const float cardHeight = 88.0f * scale;
		const float x = width - margin - cardWidth;
		const float y = height - margin - cardHeight;
		const float centerX = x + cardWidth * 0.5f;

		if (endlessFocused)
		{
			const float outline = 3.0f * scale;
			Ui_Rect(x - outline, y - outline, cardWidth + outline * 2.0f, cardHeight + outline * 2.0f, &COLOR_WHITE);
		}
		Ui_Rect(x, y, cardWidth, cardHeight, endlessFocused && unlocked ? &COLOR_SELECT : &COLOR_PANEL);
		Ui_CenterText(centerX, y + 12.0f * scale, static_cast<int>(24.0f * scale) + 1,
			"スコアアタックモード", unlocked || endlessFocused ? &COLOR_WHITE : &COLOR_GRAY);
		char subtext[64];
		if (!unlocked)
		{
			std::snprintf(subtext, sizeof(subtext), "BIOS GATEクリアで解放");
		}
		else if (data->endlessBestScore > 0)
		{
			std::snprintf(subtext, sizeof(subtext), "BEST %d / WAVE %d",
				data->endlessBestScore, data->endlessBestWave);
		}
		else
		{
			std::snprintf(subtext, sizeof(subtext), "∞ WAVE");
		}
		Ui_CenterText(centerX, y + 51.0f * scale, static_cast<int>(16.0f * scale) + 1,
			subtext, unlocked ? &COLOR_CYAN : &COLOR_GRAY);
	}

	void DrawControls(const GameData* data, int height, float scale)
	{
		const bool canDeploy = endlessFocused ? IsEndlessUnlocked(data) : CanDeploy(data, mapCursor);
		const int fontSize = static_cast<int>(17.0f * scale) + 1;
		Ui_Text(24.0f * scale, height - 73.0f * scale, fontSize,
			endlessFocused ? "←：ステージマップへ" : "↑：次へ　↓：前へ　→：スコアアタックへ", &COLOR_WHITE);
		Ui_Text(24.0f * scale, height - 45.0f * scale, fontSize,
			canDeploy ? "Enter：出撃　ESC：ロビーへ" : "ESC：ロビーへ", &COLOR_GRAY);
	}
}

SceneId StageSelect_Update(GameData* data, float deltaSeconds)
{
	UpdateSelection(deltaSeconds);
	if (Ui_IsBack()) return SCENE_LOBBY;
	if (!Ui_IsDecide()) return SCENE_STAGE_SELECT;

	if (endlessFocused)
	{
		if (!IsEndlessUnlocked(data)) return SCENE_STAGE_SELECT;
		data->selectedStage = 0;
		data->endlessMode = true;
		return SCENE_GAME_PLAY;
	}

	if (!CanDeploy(data, mapCursor)) return SCENE_STAGE_SELECT;
	data->selectedStage = mapCursor;
	data->endlessMode = false;
	return SCENE_GAME_PLAY;
}

void StageSelect_Draw(const GameData* data, int width, int height)
{
	const float scale = std::fmin(1.0f, std::fmin(width / 840.0f, height / 500.0f));
	DrawStageMap(data, width, height, scale);
	Ui_CenterText(width * 0.5f, 36.0f * scale, static_cast<int>(40.0f * scale) + 1, "ステージ選択", &COLOR_CYAN);
	DrawControls(data, height, scale);
	DrawEndlessCard(data, width, height, scale);
}
