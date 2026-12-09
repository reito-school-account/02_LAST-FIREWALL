#pragma once

#include "Observer.h"
#include "player.h"
#include <array>

// レベルアップのたびに出る強化フェーズ。
// バフ・新しいオブザーバー・オブザーバーの強化・進化から、LEVEL_UP_OFFER_COUNT 枚の候補を出して1つ選ばせる。
constexpr int LEVEL_UP_OFFER_COUNT = 3;

enum class LevelUpPhase
{
	Inactive,
	Choosing,
	Placing   // 新しいオブザーバーを置く場所をマウスで決めている
};

enum class LevelUpCardType
{
	Buff,
	NewObserver,
	UpgradeObserver,
	Evolve
};

struct LevelUpCard
{
	LevelUpCardType type;
	int id;                  // Buff: BuffKind、NewObserver: ObserverKind、Upgrade/Evolve: 対象の番号
	ObserverKind evolved;    // Evolve のとき：進化後の姿
	ObserverKind partner;    // Evolve のとき：組み合わせる特殊オブザーバー
};

struct LevelUp
{
	LevelUpPhase phase = LevelUpPhase::Inactive;
	int pending = 0;         // 選び終えていないレベルアップの回数
	std::array<LevelUpCard, LEVEL_UP_OFFER_COUNT> cards{};
	int cardCount = 0;
	int selected = 0;
	GSvector2 previewPosition{};
	bool previewValid = false;
};

void LevelUp_Grant(LevelUp& levelUp, int levelsGained, const Player& player, const ObserverManager& observers);
void LevelUp_Update(LevelUp& levelUp, Player& player, ObserverManager& observers, const GSrect& arena, GSvector2 core);
void LevelUp_Draw(const LevelUp& levelUp, const Player& player, const ObserverManager& observers, const GSrect& arena);
