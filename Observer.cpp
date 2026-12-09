#include "Observer.h"

#include "ui.h"
#include <GSgraphics_util.h>
#include <cmath>
#include <cstdio>

namespace
{
	struct KindInfo
	{
		const char* name;
		const char* description;
		const char* glyph;   // 本体に描く1文字
		ObserverClass cls;
		GScolor color;
	};

	// ObserverKind の並びと同じ順。
	const KindInfo KINDS[OBSERVER_KIND_COUNT]=
	{
		{ "キャノン",           "低レート高ダメージ",     "砲", ObserverClass::Attack,  { 1.00f, 0.62f, 0.22f, 1.0f } },
		{ "タレット",           "標準的な自動攻撃",       "標", ObserverClass::Attack,  { 0.40f, 0.90f, 1.00f, 1.0f } },
		{ "ガトリング",         "高レート小ダメージ",     "連", ObserverClass::Attack,  { 1.00f, 0.92f, 0.30f, 1.0f } },
		{ "回復タレット",       "範囲内を定期的に回復",   "癒", ObserverClass::Special, { 0.38f, 1.00f, 0.60f, 1.0f } },
		{ "ブラストエリア",     "一定間隔で範囲攻撃",     "爆", ObserverClass::Special, { 1.00f, 0.40f, 0.30f, 1.0f } },
		{ "ダミー",             "ヘイトを集める",         "囮", ObserverClass::Special, { 0.80f, 0.82f, 0.90f, 1.0f } },
		{ "ノックバック",       "敵を押し返す",           "押", ObserverClass::Special, { 0.72f, 0.52f, 1.00f, 1.0f } },
		{ "スロウフィールド",   "範囲内の敵を足止め",     "遅", ObserverClass::Special, { 0.30f, 0.62f, 1.00f, 1.0f } },
		{ "デバフビーコン",     "敵の攻撃・防御を下げる", "弱", ObserverClass::Special, { 1.00f, 0.42f, 0.80f, 1.0f } },
		{ "ドレイン",           "攻撃で体力を吸い取る",   "吸", ObserverClass::Evolved, { 0.38f, 1.00f, 0.60f, 1.0f } },
		{ "ミサイル",           "広範囲の爆風ダメージ",   "弾", ObserverClass::Evolved, { 1.00f, 0.40f, 0.30f, 1.0f } },
		{ "バズーカ",           "吹き飛ばしてダメージ",   "飛", ObserverClass::Evolved, { 0.72f, 0.52f, 1.00f, 1.0f } },
		{ "スロウタレット",     "足止めしながら攻撃",     "凍", ObserverClass::Evolved, { 0.30f, 0.62f, 1.00f, 1.0f } },
		{ "ディヴィジョンタレット", "割合ダメージ",       "割", ObserverClass::Evolved, { 1.00f, 0.42f, 0.80f, 1.0f } }
	};

	// ---- 調整値（距離はピクセル、時間は秒）----
	constexpr float DAMAGE_PER_LEVEL = 0.25f;        // レベルが1上がるごとの攻撃力の増加（Lv5で2倍）
	constexpr float RANGE_PER_LEVEL = 10.0f;         // 攻撃オブザーバーの射程の伸び
	constexpr float PULSE_SECONDS = 0.35f;           // 範囲効果の表示時間
	constexpr float ATTACK_EFFECT_SECONDS = 0.10f;   // 攻撃の線の表示時間
	constexpr float DECOY_RESPAWN_SECONDS = 25.0f;   // ダミーが壊れてから復活するまで
	constexpr float DRAIN_PLAYER_RATE = 0.40f;       // ドレイン：与えたダメージのうちプレイヤーが回復する割合
	constexpr float DRAIN_CORE_RATE = 0.20f;         // 同じく、コアが回復する割合
	constexpr float MISSILE_SPLASH_RATE = 0.70f;     // ミサイル：爆風が周りの敵に与える割合
	constexpr float MISSILE_RADIUS = 70.0f;          // ミサイルの爆風半径（Lv1）
	constexpr float BAZOOKA_RADIUS = 50.0f;          // バズーカ：着弾点から吹き飛ぶ範囲
	constexpr float BAZOOKA_KNOCK_SPEED = 520.0f;    // バズーカの吹き飛ばし初速
	constexpr float SLOW_HIT_SECONDS = 2.0f;         // スロウタレット：足止めの持続時間
	constexpr float SLOW_HIT_SCALE = 0.5f;           // 足止め中の移動速度の倍率
	constexpr float DIVISION_PER_LEVEL = 0.10f;      // ディヴィジョン：割合の増加（レベルごと）

	struct AttackStats
	{
		float range;// 攻撃オブザーバーの射程。進化オブザーバーはこの値を元に計算する。
		float interval;// 攻撃間隔
		float damage;   // 攻撃オブザーバーの攻撃力。進化オブザーバーはこの値を元に計算する。
		float divisionPercent;   // ディヴィジョンに進化したときの最大HP割合
		float divisionInterval;  // 同じく攻撃間隔（割合ダメージなので元より遅くしてある）
	};

	AttackStats GetAttackStats(ObserverKind base)
	{
		switch (base)
		{
		case ObserverKind::Cannon:  return { 320.0f, 1.80f, 36.0f, 0.50f, 1.80f };
		case ObserverKind::Gatling: return { 200.0f, 0.15f,  4.0f, 0.20f, 0.50f };
		default:                    return { 240.0f, 0.60f, 10.0f, 0.30f, 0.90f };
		}
	}

	const KindInfo& Info(ObserverKind kind)
	{
		return KINDS[static_cast<int>(kind)];
	}

	bool IsAttackKind(ObserverKind kind)
	{
		return Info(kind).cls == ObserverClass::Attack;
	}

	float DistanceSquared(GSvector2 a, GSvector2 b)
	{
		const float dx = b.x - a.x;
		const float dy = b.y - a.y;
		return dx * dx + dy * dy;
	}

	// 範囲内にいるかどうか。距離の二乗で比較する。
	bool IsWithin(GSvector2 a, GSvector2 b, float radius)
	{
		return DistanceSquared(a, b) <= radius * radius;
	}

	float LevelScale(int level)
	{
		return 1.0f + DAMAGE_PER_LEVEL * (level - 1);
	}

	float DecoyMaxHp(int level)
	{
		return 60.0f + 30.0f * level;// Lv1で90、Lv5で210
	}

	// 特殊オブザーバーの効果範囲。回復・範囲攻撃・ノックバック・スロウ・デバフで共通。
	float EffectRadius(ObserverKind kind, int level)
	{
		switch (kind)
		{
		case ObserverKind::Healer:       return 150.0f + 10.0f * level;
		case ObserverKind::Blast:        return 100.0f + 12.0f * level;
		case ObserverKind::Knockback:    return 110.0f + 10.0f * level;
		case ObserverKind::SlowField:    return 120.0f + 14.0f * level;
		case ObserverKind::DebuffBeacon: return 130.0f + 12.0f * level;
		default:                         return 0.0f;
		}
	}

	// 発動の間隔。レベルが上がるほど短い。
	float SpecialInterval(ObserverKind kind, int level)
	{
		switch (kind)
		{
		case ObserverKind::Healer:    return 2.5f - 0.2f * (level - 1);
		case ObserverKind::Blast:     return 4.0f - 0.3f * (level - 1);
		case ObserverKind::Knockback: return 3.5f - 0.3f * (level - 1);
		default:                      return 1.0f;
		}
	}

	float SlowFieldScale(int level)
	{
		return 0.65f - 0.075f * (level - 1);   // Lv1で65％、Lv5で35％の速度
	}

	StageEnemy* FindNearest(std::vector<StageEnemy>& enemies, GSvector2 from, float range)
	{
		float closest = range * range;
		StageEnemy* target = nullptr;
		for (StageEnemy& enemy : enemies)
		{
			if (enemy.hp <= 0) continue;
			const float distance = DistanceSquared(from, enemy.position);
			if (distance <= closest)
			{
				closest = distance;
				target = &enemy;
			}
		}
		return target;
	}

	// ダメージを与え、実際に削れたぶんを返す。
	int Hit(StageEnemy& enemy, float damage)
	{
		if (enemy.hp <= 0) return 0;
		int amount = static_cast<int>(damage * enemy.damageTakenScale + 0.5f);
		if (amount < 1) amount = 1;
		const int dealt = amount < enemy.hp ? amount : enemy.hp;
		enemy.hp -= amount;
		return dealt;
	}

	void Knock(StageEnemy& enemy, GSvector2 from, float speed)
	{
		float dx = enemy.position.x - from.x;
		float dy = enemy.position.y - from.y;
		float length = std::sqrt(dx * dx + dy * dy);
		if (length < 0.001f)
		{
			dx = 0.0f;
			dy = -1.0f;
			length = 1.0f;
		}
		enemy.knockVelocity = { dx / length * speed, dy / length * speed };
	}

	// 攻撃オブザーバーと進化オブザーバーの攻撃間隔。ディヴィジョンは割合ダメージなので、元より遅くしてある。
	void StartPulse(PlacedObserver& unit, GSvector2 center, float radius)
	{
		unit.pulseCenter = center;
		unit.pulseRadius = radius;
		unit.pulseSeconds = PULSE_SECONDS;
	}

	void HealCore(int& coreHp, int coreMaxHp, int amount)
	{
		if (coreHp <= 0) return;
		coreHp += amount;
		if (coreHp > coreMaxHp) coreHp = coreMaxHp;
	}

	// 範囲内の敵に、足止めと弱体化を毎フレーム書き込む。
	void ApplyField(const PlacedObserver& unit, std::vector<StageEnemy>& enemies)
	{
		if (unit.kind != ObserverKind::SlowField && unit.kind != ObserverKind::DebuffBeacon) return;
		const float radius = EffectRadius(unit.kind, unit.level);

		for (StageEnemy& enemy : enemies)
		{
			if (!IsWithin(unit.position, enemy.position, radius)) continue;

			if (unit.kind == ObserverKind::SlowField)
			{
				enemy.fieldSlowScale = std::fmin(enemy.fieldSlowScale, SlowFieldScale(unit.level));
			}
			else
			{
				enemy.attackScale = std::fmin(enemy.attackScale, 1.0f - 0.10f * unit.level);
				enemy.damageTakenScale = std::fmax(enemy.damageTakenScale, 1.0f + 0.08f * unit.level);
			}
		}
	}

	ObserverKind AttackBase(const PlacedObserver& unit)
	{
		return IsAttackKind(unit.kind) ? unit.kind : unit.baseKind;
	}

	float AttackInterval(const PlacedObserver& unit)
	{
		const AttackStats stats = GetAttackStats(AttackBase(unit));
		return unit.kind == ObserverKind::Division ? stats.divisionInterval : stats.interval;
	}

	// 攻撃オブザーバーと進化オブザーバーの1回の攻撃。撃てたら true。
	bool FireAttack(PlacedObserver& unit, std::vector<StageEnemy>& enemies, Player& player,
		GSvector2 core, int& coreHp, int coreMaxHp, float damageScale)
	{
		const AttackStats stats = GetAttackStats(AttackBase(unit));
		StageEnemy* target = FindNearest(enemies, unit.position, stats.range + RANGE_PER_LEVEL * (unit.level - 1));
		if (target == nullptr) return false;

		const float damage = stats.damage * LevelScale(unit.level) * damageScale;
		const GSvector2 hitPosition = target->position;

		switch (unit.kind)
		{
		case ObserverKind::Drain:
		{
			const int dealt = Hit(*target, damage);
			int toPlayer = static_cast<int>(dealt * DRAIN_PLAYER_RATE + 0.5f);
			int toCore = static_cast<int>(dealt * DRAIN_CORE_RATE + 0.5f);
			if (dealt > 0 && toPlayer < 1) toPlayer = 1;
			Player_Heal(player, toPlayer);
			HealCore(coreHp, coreMaxHp, toCore);
			break;
		}
		case ObserverKind::Missile:
		{
			const float radius = MISSILE_RADIUS + 8.0f * (unit.level - 1);
			Hit(*target, damage);
			for (StageEnemy& enemy : enemies)
			{
				if (&enemy != target && IsWithin(hitPosition, enemy.position, radius))
				{
					Hit(enemy, damage * MISSILE_SPLASH_RATE);
				}
			}
			StartPulse(unit, hitPosition, radius);
			break;
		}
		case ObserverKind::Bazooka:
		{
			Hit(*target, damage);
			const float speed = BAZOOKA_KNOCK_SPEED + 40.0f * (unit.level - 1);
			for (StageEnemy& enemy : enemies)
			{
				if (enemy.hp > 0 && IsWithin(hitPosition, enemy.position, BAZOOKA_RADIUS))
				{
					Knock(enemy, unit.position, speed);
				}
			}
			StartPulse(unit, hitPosition, BAZOOKA_RADIUS);
			break;
		}
		case ObserverKind::SlowTurret:
			Hit(*target, damage);
			target->hitSlowSeconds = SLOW_HIT_SECONDS;
			target->hitSlowScale = SLOW_HIT_SCALE;
			break;
		case ObserverKind::Division:
		{
			// 最大HPの○％。攻撃の種類で割合が変わり、レベルでも少し伸びる。
			const float percent = stats.divisionPercent * (1.0f + DIVISION_PER_LEVEL * (unit.level - 1));
			const float maxHp = static_cast<float>(target->maxHp > 0 ? target->maxHp : Enemy_GetStats(target->kind).hp);
			Hit(*target, maxHp * percent * damageScale);
			break;
		}
		default:
			Hit(*target, damage);
			break;
		}

		unit.aimTo = hitPosition;
		unit.effectSeconds = ATTACK_EFFECT_SECONDS;
		return true;
	}

	// 回復・範囲攻撃・ノックバック。条件がそろったときだけ発動して、間隔を空ける。
	bool ActivateSpecial(PlacedObserver& unit, std::vector<StageEnemy>& enemies, Player& player,
		GSvector2 core, int& coreHp, int coreMaxHp, float damageScale)
	{
		const float radius = EffectRadius(unit.kind, unit.level);

		switch (unit.kind)
		{
		case ObserverKind::Healer:
		{
			const int amount = 3 + 2 * unit.level;
			bool healed = false;
			if (player.hp > 0 && player.hp < player.stats.maxHp && IsWithin(unit.position, player.position, radius))
			{
				Player_Heal(player, amount);
				healed = true;
			}
			if (coreHp > 0 && coreHp < coreMaxHp && IsWithin(unit.position, core, radius))
			{
				HealCore(coreHp, coreMaxHp, amount);
				healed = true;
			}
			if (healed) StartPulse(unit, unit.position, radius);
			return healed;
		}
		case ObserverKind::Blast:
		case ObserverKind::Knockback:
		{
			bool found = false;
			for (StageEnemy& enemy : enemies)
			{
				if (enemy.hp <= 0 || !IsWithin(unit.position, enemy.position, radius)) continue;
				found = true;
				if (unit.kind == ObserverKind::Blast)
				{
					Hit(enemy, (30.0f + 10.0f * (unit.level - 1)) * damageScale);
				}
				else
				{
					Knock(enemy, unit.position, 480.0f + 80.0f * unit.level);
				}
			}
			if (found) StartPulse(unit, unit.position, radius);
			return found;
		}
		default:
			return false;
		}
	}

	void UpdateDecoy(PlacedObserver& unit, float deltaSeconds)
	{
		if (unit.hp > 0.0f) return;
		unit.respawnSeconds -= deltaSeconds;
		if (unit.respawnSeconds <= 0.0f)
		{
			unit.respawnSeconds = 0.0f;
			unit.hp = DecoyMaxHp(unit.level);
		}
	}

	void DrawDisc(GSvector2 position, float radius, const GScolor& color)
	{
		gsDrawCircle2D(&position, 0.0f, 360.0f, radius, 0.0f, 24.0f, &color);
	}

	void DrawRing(GSvector2 position, float radius, float thickness, const GScolor& color)
	{
		gsDrawCircle2D(&position, 0.0f, 360.0f, radius, radius - thickness, 40.0f, &color);
	}

	GScolor WithAlpha(GScolor color, float alpha)
	{
		color.a = alpha;
		return color;
	}

	void DrawEffectArea(const PlacedObserver& unit)
	{
		const KindInfo& info = Info(unit.kind);
		const float radius = EffectRadius(unit.kind, unit.level);
		if (radius <= 0.0f) return;

		const bool isField = unit.kind == ObserverKind::SlowField || unit.kind == ObserverKind::DebuffBeacon;
		if (isField) DrawDisc(unit.position, radius, WithAlpha(info.color, 0.07f));
		DrawRing(unit.position, radius, 2.0f, WithAlpha(info.color, isField ? 0.32f : 0.14f));
	}

	void DrawAttackLine(const PlacedObserver& unit)
	{
		if (unit.effectSeconds <= 0.0f) return;
		const GScolor color = Info(unit.kind).color;
		const bool heavy = AttackBase(unit) == ObserverKind::Cannon;
		const float size = heavy ? 4.0f : 2.0f;

		for (int i = 0; i <= 10; ++i)
		{
			const float t = i / 10.0f;
			const GSvector2 point = {
				unit.position.x + (unit.aimTo.x - unit.position.x) * t,
				unit.position.y + (unit.aimTo.y - unit.position.y) * t
			};
			DrawDisc(point, size, color);
		}
		DrawRing(unit.aimTo, heavy ? 22.0f : 15.0f, 2.0f, WithAlpha(color, 0.9f));
	}

	void DrawPulse(const PlacedObserver& unit)
	{
		if (unit.pulseSeconds <= 0.0f) return;
		const float progress = 1.0f - unit.pulseSeconds / PULSE_SECONDS;
		const float radius = unit.pulseRadius * (0.35f + 0.65f * progress);
		DrawRing(unit.pulseCenter, radius, 4.0f, WithAlpha(Info(unit.kind).color, 1.0f - progress));
	}

	void DrawBody(const PlacedObserver& unit)
	{
		const KindInfo& info = Info(unit.kind);
		const GSvector2 position = unit.position;
		const bool broken = unit.kind == ObserverKind::Dummy && unit.hp <= 0.0f;
		const float alpha = broken ? 0.25f : 1.0f;
		const GScolor bodyColor = WithAlpha(info.color, alpha);
		const GScolor inner = { 0.05f, 0.09f, 0.16f, alpha };
		const GScolor glyphColor = WithAlpha(COLOR_WHITE, alpha);

		if (info.cls == ObserverClass::Evolved)
		{
			DrawRing(position, OBSERVER_RADIUS + 8.0f, 3.0f, COLOR_WHITE);
		}
		DrawDisc(position, OBSERVER_RADIUS + 3.0f, WithAlpha(info.color, 0.22f * alpha));
		Ui_Rect(position.x - 12.0f, position.y - 12.0f, 24.0f, 24.0f, &bodyColor);
		Ui_Rect(position.x - 10.0f, position.y - 10.0f, 20.0f, 20.0f, &inner);
		Ui_CenterText(position.x, position.y - 8.0f, 16, info.glyph, &glyphColor);

		// レベルの目印
		const float pipStart = position.x - (unit.level * 6.0f - 2.0f) / 2.0f;
		for (int i = 0; i < unit.level; ++i)
		{
			Ui_Rect(pipStart + i * 6.0f, position.y + 17.0f, 4.0f, 4.0f, &bodyColor);
		}

		if (unit.kind == ObserverKind::Dummy)
		{
			if (broken)
			{
				char text[16];
				std::snprintf(text, sizeof(text), "%.0f", std::ceil(unit.respawnSeconds));
				Ui_CenterText(position.x, position.y - 34.0f, 14, text, &COLOR_WHITE);
			}
			else
			{
				const float maxHp = DecoyMaxHp(unit.level);
				Ui_Rect(position.x - 16.0f, position.y - 26.0f, 32.0f, 4.0f, &inner);
				Ui_Rect(position.x - 16.0f, position.y - 26.0f, 32.0f * unit.hp / maxHp, 4.0f, &info.color);
			}
		}
	}
}

const char* Observer_Name(ObserverKind kind)
{
	return Info(kind).name;
}

const char* Observer_Description(ObserverKind kind)
{
	return Info(kind).description;
}

ObserverClass Observer_Class(ObserverKind kind)
{
	return Info(kind).cls;
}

ObserverKind Observer_EvolvedKind(ObserverKind special)
{
	switch (special)
	{
	case ObserverKind::Healer:       return ObserverKind::Drain;
	case ObserverKind::Blast:        return ObserverKind::Missile;
	case ObserverKind::Knockback:    return ObserverKind::Bazooka;
	case ObserverKind::SlowField:    return ObserverKind::SlowTurret;
	case ObserverKind::DebuffBeacon: return ObserverKind::Division;
	default:                         return ObserverKind::Count;
	}
}

int ObserverManager_Find(const ObserverManager& manager, ObserverKind kind)
{
	for (size_t i = 0; i < manager.units.size(); ++i)
	{
		if (manager.units[i].kind == kind) return static_cast<int>(i);
	}
	return -1;
}

void ObserverManager_Add(ObserverManager& manager, ObserverKind kind, GSvector2 position)
{
	PlacedObserver unit = {};
	unit.kind = kind;
	unit.baseKind = kind;
	unit.level = 1;
	unit.position = position;
	if (kind == ObserverKind::Dummy) unit.hp = DecoyMaxHp(unit.level);
	manager.units.push_back(unit);
}

void ObserverManager_Upgrade(ObserverManager& manager, int index)
{
	PlacedObserver& unit = manager.units[index];
	if (unit.level >= OBSERVER_MAX_LEVEL) return;

	const float before = DecoyMaxHp(unit.level);
	++unit.level;
	// 壊れていないダミーは、増えたぶんの耐久力をその場で得る。
	if (unit.kind == ObserverKind::Dummy && unit.hp > 0.0f) unit.hp += DecoyMaxHp(unit.level) - before;
}

void ObserverManager_Evolve(ObserverManager& manager, int attackIndex, ObserverKind evolved)
{
	PlacedObserver& unit = manager.units[attackIndex];
	unit.baseKind = unit.kind;
	unit.kind = evolved;
	unit.cooldown = 0.0f;
}

void ObserverManager_Update(ObserverManager& manager, std::vector<StageEnemy>& enemies, Player& player,
	GSvector2 core, int& coreHp, int coreMaxHp, float deltaSeconds)
{
	for (StageEnemy& enemy : enemies)
	{
		enemy.fieldSlowScale = 1.0f;
		enemy.attackScale = 1.0f;
		enemy.damageTakenScale = 1.0f;
	}
	for (const PlacedObserver& unit : manager.units) ApplyField(unit, enemies);

	// オーバークロック中は全オブザーバーの間隔が縮み、威力が上がる。終了後は逆。
	const float clock = Player_OverclockScale(player);
	const float damageScale = Buff_AttackScale(player.buffLevel[BUFF_ATTACK]) * clock;
	const float attackRate = Buff_AttackSpeedScale(player.buffLevel[BUFF_ATTACK_SPEED]) * clock;

	for (PlacedObserver& unit : manager.units)
	{
		unit.effectSeconds -= deltaSeconds;
		unit.pulseSeconds -= deltaSeconds;

		switch (Observer_Class(unit.kind))
		{
		case ObserverClass::Attack:
		case ObserverClass::Evolved:
			unit.cooldown -= deltaSeconds * attackRate;
			if (unit.cooldown <= 0.0f)
			{
				unit.cooldown = 0.0f;
				if (FireAttack(unit, enemies, player, core, coreHp, coreMaxHp, damageScale))
				{
					unit.cooldown = AttackInterval(unit);
				}
			}
			break;
		case ObserverClass::Special:
			if (unit.kind == ObserverKind::Dummy)
			{
				UpdateDecoy(unit, deltaSeconds);
				break;
			}
			unit.cooldown -= deltaSeconds * clock;
			if (unit.cooldown <= 0.0f)
			{
				unit.cooldown = 0.0f;
				if (ActivateSpecial(unit, enemies, player, core, coreHp, coreMaxHp, damageScale))
				{
					unit.cooldown = SpecialInterval(unit.kind, unit.level);
				}
			}
			break;
		}
	}
}

// ダミーのオブザーバーを探す。壊れていないものがあれば返す。
PlacedObserver* ObserverManager_FindDecoy(ObserverManager& manager)
{
	for (PlacedObserver& unit : manager.units)
	{
		if (unit.kind == ObserverKind::Dummy && unit.hp > 0.0f) return &unit;
	}
	return nullptr;
}

// ダミーのオブザーバーにダメージを与える。壊れたら復活までの時間をセットする。
void Observer_DamageDecoy(PlacedObserver& decoy, float damage)
{
	decoy.hp -= damage;
	if (decoy.hp <= 0.0f)
	{
		decoy.hp = 0.0f;
		decoy.respawnSeconds = DECOY_RESPAWN_SECONDS;
	}
}

void ObserverManager_Draw(const ObserverManager& manager)
{
	for (const PlacedObserver& unit : manager.units) DrawEffectArea(unit);
	for (const PlacedObserver& unit : manager.units) DrawPulse(unit);
	for (const PlacedObserver& unit : manager.units) DrawAttackLine(unit);
	for (const PlacedObserver& unit : manager.units) DrawBody(unit);
}
