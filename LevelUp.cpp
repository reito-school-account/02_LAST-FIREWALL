#include "LevelUp.h"

#include "ui.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

namespace
{
	constexpr float PLACE_MIN_GAP = 40.0f;        // 他のオブザーバーとの最小距離
	constexpr float PLACE_CORE_CLEARANCE = 64.0f; // コアとの最小距離
	constexpr float PLACE_EDGE_MARGIN = 16.0f;    // 画面端の余白

	const GScolor TAG_BUFF = { 0.50f, 1.00f, 0.62f, 1.0f };
	const GScolor TAG_ATTACK = { 1.00f, 0.66f, 0.30f, 1.0f };
	const GScolor TAG_SPECIAL = { 0.52f, 0.82f, 1.00f, 1.0f };
	const GScolor TAG_EVOLVE = { 1.00f, 0.86f, 0.30f, 1.0f };

	bool IsWithin(GSvector2 a, GSvector2 b, float radius)
	{
		const float dx = b.x - a.x;
		const float dy = b.y - a.y;
		return dx * dx + dy * dy <= radius * radius;
	}

	// 進化できる組み合わせを集める。攻撃オブザーバーと特殊オブザーバーが、どちらも進化レベルに達していること。
	void CollectEvolutions(const ObserverManager& observers, std::vector<LevelUpCard>& cards)
	{
		for (size_t i = 0; i < observers.units.size(); ++i)
		{
			const PlacedObserver& attack = observers.units[i];
			if (Observer_Class(attack.kind) != ObserverClass::Attack || attack.level < OBSERVER_EVOLVE_LEVEL) continue;

			for (const PlacedObserver& special : observers.units)
			{
				if (Observer_Class(special.kind) != ObserverClass::Special || special.level < OBSERVER_EVOLVE_LEVEL) continue;

				const ObserverKind evolved = Observer_EvolvedKind(special.kind);
				if (evolved == ObserverKind::Count || ObserverManager_Find(observers, evolved) >= 0) continue;
				cards.push_back({ LevelUpCardType::Evolve, static_cast<int>(i), evolved, special.kind });
			}
		}
	}

	void CollectOrdinaryCards(const Player& player, const ObserverManager& observers, std::vector<LevelUpCard>& cards)
	{
		for (int kind = 0; kind < BUFF_COUNT; ++kind)
		{
			if (player.buffLevel[kind] < BUFF_MAX_LEVEL)
			{
				cards.push_back({ LevelUpCardType::Buff, kind, ObserverKind::Count, ObserverKind::Count });
			}
		}
		for (int kind = 0; kind < OBSERVER_KIND_COUNT; ++kind)
		{
			const ObserverKind observer = static_cast<ObserverKind>(kind);
			if (Observer_Class(observer) == ObserverClass::Evolved) continue;
			if (ObserverManager_Find(observers, observer) >= 0) continue;
			cards.push_back({ LevelUpCardType::NewObserver, kind, ObserverKind::Count, ObserverKind::Count });
		}
		for (size_t i = 0; i < observers.units.size(); ++i)
		{
			if (observers.units[i].level < OBSERVER_MAX_LEVEL)
			{
				cards.push_back({ LevelUpCardType::UpgradeObserver, static_cast<int>(i),
					ObserverKind::Count, ObserverKind::Count });
			}
		}
	}

	// 候補を3枚そろえる。進化できるものがあれば、必ず1枚目に入れて取りこぼさないようにする。
	void OfferCards(LevelUp& levelUp, const Player& player, const ObserverManager& observers)
	{
		levelUp.cardCount = 0;
		levelUp.selected = 0;
		if (levelUp.pending <= 0)
		{
			levelUp.phase = LevelUpPhase::Inactive;
			return;
		}

		static std::mt19937 random{ std::random_device{}() };
		std::vector<LevelUpCard> evolutions;
		std::vector<LevelUpCard> pool;
		CollectEvolutions(observers, evolutions);
		CollectOrdinaryCards(player, observers, pool);
		std::shuffle(evolutions.begin(), evolutions.end(), random);
		std::shuffle(pool.begin(), pool.end(), random);

		if (!evolutions.empty()) levelUp.cards[levelUp.cardCount++] = evolutions[0];
		for (size_t i = 0; i < pool.size() && levelUp.cardCount < LEVEL_UP_OFFER_COUNT; ++i)
		{
			levelUp.cards[levelUp.cardCount++] = pool[i];
		}

		if (levelUp.cardCount == 0)
		{
			// 強化しきっていて選べるものがない。
			levelUp.pending = 0;
			levelUp.phase = LevelUpPhase::Inactive;
			return;
		}
		levelUp.phase = LevelUpPhase::Choosing;
	}

	void FinishPick(LevelUp& levelUp, const Player& player, const ObserverManager& observers)
	{
		--levelUp.pending;
		OfferCards(levelUp, player, observers);
	}

	bool CanPlace(GSvector2 position, const GSrect& arena, const ObserverManager& observers, GSvector2 core)
	{
		if (position.x < arena.left + PLACE_EDGE_MARGIN || position.x > arena.right - PLACE_EDGE_MARGIN) return false;
		if (position.y < arena.top + PLACE_EDGE_MARGIN || position.y > arena.bottom - PLACE_EDGE_MARGIN) return false;
		if (IsWithin(position, core, PLACE_CORE_CLEARANCE)) return false;
		for (const PlacedObserver& unit : observers.units)
		{
			if (IsWithin(position, unit.position, PLACE_MIN_GAP)) return false;
		}
		return true;
	}

	void ReadPlacementPosition(LevelUp& levelUp, const GSrect& arena, const ObserverManager& observers, GSvector2 core)
	{
		int mouseX = 0;
		int mouseY = 0;
		gsGetMouseCursorPosition(&mouseX, &mouseY);
		levelUp.previewPosition = { static_cast<float>(mouseX), static_cast<float>(mouseY) };
		levelUp.previewValid = CanPlace(levelUp.previewPosition, arena, observers, core);
	}

	void ChooseCard(LevelUp& levelUp, Player& player, ObserverManager& observers, const GSrect& arena, GSvector2 core)
	{
		const LevelUpCard& card = levelUp.cards[levelUp.selected];
		switch (card.type)
		{
		case LevelUpCardType::Buff:
			++player.buffLevel[card.id];
			FinishPick(levelUp, player, observers);
			break;
		case LevelUpCardType::UpgradeObserver:
			ObserverManager_Upgrade(observers, card.id);
			FinishPick(levelUp, player, observers);
			break;
		case LevelUpCardType::Evolve:
			ObserverManager_Evolve(observers, card.id, card.evolved);
			FinishPick(levelUp, player, observers);
			break;
		case LevelUpCardType::NewObserver:
			levelUp.phase = LevelUpPhase::Placing;
			ReadPlacementPosition(levelUp, arena, observers, core);
			break;
		}
	}

	// カードの上に出す種別。バフ／攻撃／特殊／進化。
	void WriteTag(const LevelUpCard& card, const ObserverManager& observers, char* text, int textSize, const GScolor** color)
	{
		*color = &TAG_SPECIAL;
		switch (card.type)
		{
		case LevelUpCardType::Buff:
			std::snprintf(text, textSize, "バフ");
			*color = &TAG_BUFF;
			return;
		case LevelUpCardType::Evolve:
			std::snprintf(text, textSize, "進化！");
			*color = &TAG_EVOLVE;
			return;
		case LevelUpCardType::NewObserver:
		{
			const bool attack = Observer_Class(static_cast<ObserverKind>(card.id)) == ObserverClass::Attack;
			std::snprintf(text, textSize, attack ? "新規　攻撃オブザーバー" : "新規　特殊オブザーバー");
			*color = attack ? &TAG_ATTACK : &TAG_SPECIAL;
			return;
		}
		case LevelUpCardType::UpgradeObserver:
		{
			const ObserverKind kind = observers.units[card.id].kind;
			const ObserverClass cls = Observer_Class(kind);
			std::snprintf(text, textSize, "強化　%s",
				cls == ObserverClass::Attack ? "攻撃オブザーバー" :
				cls == ObserverClass::Special ? "特殊オブザーバー" : "進化オブザーバー");
			*color = cls == ObserverClass::Attack ? &TAG_ATTACK :
				cls == ObserverClass::Special ? &TAG_SPECIAL : &TAG_EVOLVE;
			return;
		}
		}
	}

	void DrawCard(const LevelUpCard& card, const Player& player, const ObserverManager& observers,
		float cardCenter, float cardTop, float scale, bool selected)
	{
		const float width = 224.0f * scale;
		const float height = 190.0f * scale;
		char tag[48];
		char level[64];
		char detail[64];
		const char* name = "";
		const GScolor* tagColor = &TAG_BUFF;

		WriteTag(card, observers, tag, sizeof(tag), &tagColor);
		level[0] = '\0';
		detail[0] = '\0';

		switch (card.type)
		{
		case LevelUpCardType::Buff:
		{
			const int now = player.buffLevel[card.id];
			name = Buff_Name(card.id);
			std::snprintf(level, sizeof(level), now == 0 ? "NEW　Lv 1" : "Lv %d → %d", now, now + 1);
			Buff_Describe(card.id, now + 1, detail, sizeof(detail));
			break;
		}
		case LevelUpCardType::NewObserver:
			name = Observer_Name(static_cast<ObserverKind>(card.id));
			std::snprintf(level, sizeof(level), "NEW　Lv 1");
			std::snprintf(detail, sizeof(detail), "%s", Observer_Description(static_cast<ObserverKind>(card.id)));
			break;
		case LevelUpCardType::UpgradeObserver:
		{
			const PlacedObserver& unit = observers.units[card.id];
			name = Observer_Name(unit.kind);
			std::snprintf(level, sizeof(level), "Lv %d → %d", unit.level, unit.level + 1);
			std::snprintf(detail, sizeof(detail), "%s", Observer_Description(unit.kind));
			break;
		}
		case LevelUpCardType::Evolve:
		{
			const PlacedObserver& unit = observers.units[card.id];
			name = Observer_Name(card.evolved);
			std::snprintf(level, sizeof(level), "%s＋%s", Observer_Name(unit.kind), Observer_Name(card.partner));
			std::snprintf(detail, sizeof(detail), "%s", Observer_Description(card.evolved));
			break;
		}
		}

		Ui_Rect(cardCenter - width / 2.0f, cardTop, width, height, selected ? &COLOR_SELECT : &COLOR_PANEL);
		if (selected)
		{
			Ui_Rect(cardCenter - width / 2.0f, cardTop, width, 3.0f * scale, tagColor);
		}
		Ui_CenterText(cardCenter, cardTop + 14.0f * scale, static_cast<int>(14.0f * scale) + 1, tag, tagColor);
		Ui_CenterText(cardCenter, cardTop + 46.0f * scale, static_cast<int>(17.0f * scale) + 1, name, &COLOR_WHITE);
		Ui_CenterText(cardCenter, cardTop + 90.0f * scale, static_cast<int>(15.0f * scale) + 1, level, tagColor);
		Ui_CenterText(cardCenter, cardTop + 128.0f * scale, static_cast<int>(15.0f * scale) + 1, detail, &COLOR_WHITE);
	}

	void DrawChoices(const LevelUp& levelUp, const Player& player, const ObserverManager& observers,
		float centerX, float centerY, float scale)
	{
		const GScolor backdrop = { 0.025f, 0.045f, 0.08f, 0.96f };
		const float width = 764.0f * scale;
		const float top = centerY - 170.0f * scale;
		char text[96];

		Ui_Rect(centerX - width / 2.0f, top, width, 340.0f * scale, &backdrop);
		Ui_CenterText(centerX, top + 16.0f * scale, static_cast<int>(28.0f * scale) + 1,
			"LEVEL UP　強化を選択", &COLOR_CYAN);
		std::snprintf(text, sizeof(text), "選択待ち %d 回　←→／A D：選ぶ　Enter／Space：決定", levelUp.pending);
		Ui_CenterText(centerX, top + 54.0f * scale, static_cast<int>(14.0f * scale) + 1, text, &COLOR_WHITE);

		for (int i = 0; i < levelUp.cardCount; ++i)
		{
			const float cardCenter = centerX + (i - (levelUp.cardCount - 1) * 0.5f) * 242.0f * scale;
			DrawCard(levelUp.cards[i], player, observers, cardCenter, top + 92.0f * scale, scale, i == levelUp.selected);
		}
	}

	void DrawPlacement(const LevelUp& levelUp, const ObserverManager& observers, float centerX, float top, float scale)
	{
		const GScolor backdrop = { 0.025f, 0.045f, 0.08f, 0.96f };
		const GScolor invalid = { 1.0f, 0.32f, 0.42f, 1.0f };
		const GScolor* markColor = levelUp.previewValid ? &COLOR_CYAN : &invalid;
		const GSvector2 position = levelUp.previewPosition;
		const LevelUpCard& card = levelUp.cards[levelUp.selected];

		Ui_Rect(position.x - 12.0f, position.y - 1.0f, 24.0f, 2.0f, markColor);
		Ui_Rect(position.x - 1.0f, position.y - 12.0f, 2.0f, 24.0f, markColor);
		Ui_Rect(centerX - 280.0f * scale, top, 560.0f * scale, 62.0f * scale, &backdrop);
		Ui_CenterText(centerX, top + 6.0f * scale, static_cast<int>(20.0f * scale) + 1,
			Observer_Name(static_cast<ObserverKind>(card.id)), &COLOR_CYAN);
		Ui_CenterText(centerX, top + 34.0f * scale, static_cast<int>(15.0f * scale) + 1,
			"マウスで位置を指定　左クリック／Enter：確定　ESC：候補へ戻る", &COLOR_WHITE);
	}
}

void LevelUp_Grant(LevelUp& levelUp, int levelsGained, const Player& player, const ObserverManager& observers)
{
	if (levelsGained <= 0) return;
	levelUp.pending += levelsGained;
	if (levelUp.phase == LevelUpPhase::Inactive) OfferCards(levelUp, player, observers);
}

void LevelUp_Update(LevelUp& levelUp, Player& player, ObserverManager& observers, const GSrect& arena, GSvector2 core)
{
	switch (levelUp.phase)
	{
	case LevelUpPhase::Choosing:
		levelUp.selected = Ui_MoveCursor(levelUp.selected, levelUp.cardCount, GKEY_LEFT, GKEY_RIGHT);
		levelUp.selected = Ui_MoveCursor(levelUp.selected, levelUp.cardCount, GKEY_A, GKEY_D);
		if (Ui_IsDecide()) ChooseCard(levelUp, player, observers, arena, core);
		break;
	case LevelUpPhase::Placing:
		if (Ui_IsBack())
		{
			levelUp.phase = LevelUpPhase::Choosing;
			break;
		}
		ReadPlacementPosition(levelUp, arena, observers, core);
		if (levelUp.previewValid && (gsGetMouseButtonTrigger(GMOUSE_BUTTON_1) || gsGetKeyTrigger(GKEY_RETURN)))
		{
			const LevelUpCard& card = levelUp.cards[levelUp.selected];
			ObserverManager_Add(observers, static_cast<ObserverKind>(card.id), levelUp.previewPosition);
			FinishPick(levelUp, player, observers);
		}
		break;
	case LevelUpPhase::Inactive:
		break;
	}
}

void LevelUp_Draw(const LevelUp& levelUp, const Player& player, const ObserverManager& observers, const GSrect& arena)
{
	if (levelUp.phase == LevelUpPhase::Inactive) return;
	const float width = arena.right - arena.left;
	const float height = arena.bottom - arena.top;
	const float centerX = arena.left + width / 2.0f;
	const float scale = std::fmin(1.0f, std::fmin(width / 840.0f, height / 450.0f));

	if (levelUp.phase == LevelUpPhase::Choosing)
	{
		DrawChoices(levelUp, player, observers, centerX, arena.top + height / 2.0f, scale);
	}
	else
	{
		DrawPlacement(levelUp, observers, centerX, arena.top + 100.0f * scale, scale);
	}
}
