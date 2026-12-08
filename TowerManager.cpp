#include "TowerManager.h"

#include "ui.h"
#include <algorithm>
#include <cmath>
#include <random>

namespace
{
	// タワーの仕様が決まったら、重複しないIDと表示名を追加する。
	// 3種類そろうまで選択画面は開かない。
	const std::vector<TowerCandidate> TOWER_CATALOG = {};

	void OfferTowers(TowerManager& manager)
	{
		if (manager.availablePlacements <= 0)
		{
			manager.phase = TowerBuildPhase::Inactive;
			return;
		}

		// 同じIDを複数登録しても、同じタワーが候補に重ならないようにする。
		std::vector<TowerCandidate> pool;
		for (const TowerCandidate& candidate : TOWER_CATALOG)
		{
			const auto duplicate = std::find_if(pool.begin(), pool.end(),
				[&](const TowerCandidate& entry) { return entry.id == candidate.id; });
			if (duplicate == pool.end()) pool.push_back(candidate);
		}
		if (pool.size() < TOWER_OFFER_COUNT)
		{
			manager.phase = TowerBuildPhase::Inactive;
			return;
		}

		static std::mt19937 random{ std::random_device{}() };
		std::shuffle(pool.begin(), pool.end(), random);
		std::copy_n(pool.begin(), TOWER_OFFER_COUNT, manager.offers.begin());
		manager.selectedOffer = 0;
		manager.phase = TowerBuildPhase::Choosing;
	}

	void ReadPlacementPosition(TowerManager& manager, const GSrect& arena)
	{
		int mouseX = 0;
		int mouseY = 0;
		gsGetMouseCursorPosition(&mouseX, &mouseY);
		manager.previewPosition = { static_cast<float>(mouseX), static_cast<float>(mouseY) };
		manager.previewValid = mouseX >= arena.left && mouseX < arena.right &&
			mouseY >= arena.top && mouseY < arena.bottom;
	}

	void DrawChoices(const TowerManager& manager, float centerX, float centerY, float scale)
	{
		const GScolor backdrop = { 0.025f, 0.045f, 0.08f, 0.96f };
		const float width = 764.0f * scale;
		const float top = centerY - 130.0f * scale;
		Ui_Rect(centerX - width / 2.0f, top, width, 260.0f * scale, &backdrop);
		Ui_CenterText(centerX, top + 25.0f * scale, static_cast<int>(28.0f * scale) + 1,
			"レベルアップ　タワーを選択", &COLOR_CYAN);

		for (int i = 0; i < TOWER_OFFER_COUNT; ++i)
		{
			const float cardCenter = centerX + (i - (TOWER_OFFER_COUNT - 1) * 0.5f) * 242.0f * scale;
			const bool selected = i == manager.selectedOffer;
			Ui_Rect(cardCenter - 112.0f * scale, top + 92.0f * scale,
				224.0f * scale, 86.0f * scale, selected ? &COLOR_SELECT : &COLOR_PANEL);
			Ui_CenterText(cardCenter, top + 121.0f * scale, static_cast<int>(18.0f * scale) + 1,
				manager.offers[i].label, &COLOR_WHITE);
		}
		Ui_CenterText(centerX, top + 210.0f * scale, static_cast<int>(16.0f * scale) + 1,
			"← →：選択　Enter：決定　ESC：ステージ選択へ", &COLOR_WHITE);
	}

	void DrawPlacement(const TowerManager& manager, float centerX, float top, float scale)
	{
		const GScolor backdrop = { 0.025f, 0.045f, 0.08f, 0.96f };
		if (manager.previewValid)
		{
			const GSvector2 position = manager.previewPosition;
			Ui_Rect(position.x - 12.0f, position.y - 1.0f, 24.0f, 2.0f, &COLOR_CYAN);
			Ui_Rect(position.x - 1.0f, position.y - 12.0f, 2.0f, 24.0f, &COLOR_CYAN);
		}
		Ui_Rect(centerX - 280.0f * scale, top, 560.0f * scale, 62.0f * scale, &backdrop);
		Ui_CenterText(centerX, top + 6.0f * scale, static_cast<int>(20.0f * scale) + 1,
			manager.offers[manager.selectedOffer].label, &COLOR_CYAN);
		Ui_CenterText(centerX, top + 34.0f * scale, static_cast<int>(15.0f * scale) + 1,
			"マウスで位置を指定　左クリック／Enter：確定　ESC：候補へ戻る", &COLOR_WHITE);
	}
}

void TowerManager_GrantPlacements(TowerManager& manager, int levelsGained)
{
	if (levelsGained <= 0) return;
	manager.availablePlacements += levelsGained;
	if (manager.phase == TowerBuildPhase::Inactive) OfferTowers(manager);
}

void TowerManager_UpdateBuild(TowerManager& manager, const GSrect& arena)
{
	switch (manager.phase)
	{
	case TowerBuildPhase::Choosing:
		manager.selectedOffer = Ui_MoveCursor(manager.selectedOffer, TOWER_OFFER_COUNT, GKEY_LEFT, GKEY_RIGHT);
		if (Ui_IsDecide())
		{
			manager.phase = TowerBuildPhase::Placing;
			ReadPlacementPosition(manager, arena);
		}
		break;
	case TowerBuildPhase::Placing:
		if (Ui_IsBack())
		{
			manager.phase = TowerBuildPhase::Choosing;
			break;
		}
		ReadPlacementPosition(manager, arena);
		if (manager.previewValid &&
			(gsGetMouseButtonTrigger(GMOUSE_BUTTON_1) || gsGetKeyTrigger(GKEY_RETURN)))
		{
			manager.placementRequests.push_back({
				manager.offers[manager.selectedOffer].id,
				manager.previewPosition
			});
			--manager.availablePlacements;
			OfferTowers(manager);
		}
		break;
	case TowerBuildPhase::Inactive:
		break;
	}
}

void TowerManager_DrawBuild(const TowerManager& manager, const GSrect& arena)
{
	if (manager.phase == TowerBuildPhase::Inactive) return;
	const float width = arena.right - arena.left;
	const float height = arena.bottom - arena.top;
	const float centerX = arena.left + width / 2.0f;
	const float scale = std::fmin(1.0f, std::fmin(width / 840.0f, height / 450.0f));

	if (manager.phase == TowerBuildPhase::Choosing)
	{
		DrawChoices(manager, centerX, arena.top + height / 2.0f, scale);
	}
	else
	{
		DrawPlacement(manager, centerX, arena.top + 100.0f * scale, scale);
	}
}
