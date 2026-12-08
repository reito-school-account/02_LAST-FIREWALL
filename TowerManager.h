#pragma once

#include <gslib.h>
#include <array>
#include <vector>

constexpr int TOWER_OFFER_COUNT = 3;

struct TowerCandidate
{
	int id;
	const char* label;
};

enum class TowerBuildPhase
{
	Inactive,
	Choosing,
	Placing
};

struct TowerPlacementRequest
{
	int candidateId;
	GSvector2 position;
};

struct TowerManager
{
	TowerBuildPhase phase = TowerBuildPhase::Inactive;
	int availablePlacements = 0;
	std::array<TowerCandidate, TOWER_OFFER_COUNT> offers{};
	int selectedOffer = 0;
	GSvector2 previewPosition{};
	bool previewValid = false;
	// タワー本体を実装したら、確定済みの配置リクエストをここから受け取る。
	std::vector<TowerPlacementRequest> placementRequests;
};

void TowerManager_GrantPlacements(TowerManager& manager, int levelsGained);
void TowerManager_UpdateBuild(TowerManager& manager, const GSrect& arena);
void TowerManager_DrawBuild(const TowerManager& manager, const GSrect& arena);
