#include "StageRun.h"

#include "ui.h"
#include <GSgraphics_util.h>
#include <cmath>
#include <cstdio>

namespace
{
	constexpr float ATTACK_RANGE = 220.0f;
	constexpr float RELAY_RANGE = 96.0f;
	constexpr float RELAY_USE_DISTANCE = 45.0f;
	constexpr float CORE_RADIUS = 26.0f;

	const GScolor ARENA_COLOR = { 0.05f, 0.09f, 0.16f, 1.0f };
	const GScolor GRID_COLOR = { 0.09f, 0.15f, 0.23f, 1.0f };
	const GScolor TRACK_COLOR = { 0.12f, 0.23f, 0.33f, 1.0f };
	const GScolor TRACK_CENTER = { 0.23f, 0.43f, 0.52f, 1.0f };
	const GScolor DAMAGE_COLOR = { 1.0f, 0.32f, 0.42f, 1.0f };
	const GScolor READY_COLOR = { 0.39f, 1.0f, 0.72f, 1.0f };

	struct EnemyStats
	{
		float speed;
		float radius;
		int hp;
		int coreDamage;
		int contactDamage;
		GScolor color;
	};

	EnemyStats GetEnemyStats(EnemyKind kind)
	{
		switch (kind)
		{
		case EnemyKind::Runner:
			return { 167.0f, 10.0f, 12, 8, 9, { 1.0f, 0.73f, 0.30f, 1.0f } };
		case EnemyKind::Brute:
			return { 69.0f, 17.0f, 48, 16, 16, { 0.83f, 0.45f, 1.0f, 1.0f } };
		default:
			return { 109.0f, 13.0f, 24, 10, 12, DAMAGE_COLOR };
		}
	}

	float DistanceSquared(GSvector2 a, GSvector2 b)
	{
		const float dx = b.x - a.x;
		const float dy = b.y - a.y;
		return dx * dx + dy * dy;
	}

	bool IsWithin(GSvector2 a, GSvector2 b, float radius)
	{
		return DistanceSquared(a, b) <= radius * radius;
	}

	const StageWave& CurrentWave(const StageRun& run)
	{
		return run.definition->waves[run.waveIndex];
	}

	void SpawnEnemies(StageRun& run, float deltaSeconds)
	{
		const StageWave& wave = CurrentWave(run);
		run.spawnTimer -= deltaSeconds;
		while (run.spawnIndex < wave.spawnCount && run.spawnTimer <= 0.0f)
		{
			const StageSpawn& spawn = wave.spawns[run.spawnIndex++];
			const StageLane& lane = run.definition->lanes[spawn.lane];
			const EnemyStats stats = GetEnemyStats(spawn.kind);
			run.enemies.push_back({ lane.points[0], spawn.kind, spawn.lane, 1, stats.hp });
			run.spawnTimer += wave.spawnInterval;
		}
	}

	void UpdateRelays(StageRun& run, float deltaSeconds)
	{
		const bool pressed = gsGetKeyTrigger(GKEY_E) != FALSE;
		size_t selected = run.relays.size();
		float closest = RELAY_USE_DISTANCE * RELAY_USE_DISTANCE;

		for (size_t i = 0; i < run.relays.size(); ++i)
		{
			StageRelay& relay = run.relays[i];
			relay.activeSeconds -= deltaSeconds;
			relay.cooldownSeconds -= deltaSeconds;
			if (!pressed || relay.cooldownSeconds > 0.0f) continue;

			const StageLane& lane = run.definition->lanes[i];
			const float distance = DistanceSquared(run.player.position, lane.points[lane.relayPoint]);
			if (distance <= closest)
			{
				selected = i;
				closest = distance;
			}
		}
		if (selected < run.relays.size())
		{
			run.relays[selected] = { 4.0f, 9.0f };
		}
	}

	void AttackNearestEnemy(StageRun& run)
	{
		if (!Player_WantsToAttack(run.player)) return;
		float closest = ATTACK_RANGE * ATTACK_RANGE;
		StageEnemy* target = nullptr;

		for (StageEnemy& enemy : run.enemies)
		{
			const float distance = DistanceSquared(run.player.position, enemy.position);
			if (distance <= closest)
			{
				closest = distance;
				target = &enemy;
			}
		}
		if (target == nullptr) return;

		target->hp -= run.player.stats.attackPower;
		run.attackFrom = run.player.position;
		run.attackTo = target->position;
		run.attackEffectSeconds = 0.10f;
		Player_OnAttack(run.player);
	}

	void AdvanceEnemy(StageEnemy& enemy, const StageLane& lane, GSvector2 core, float travel)
	{
		while (travel > 0.0f && enemy.nextPoint <= lane.pointCount)
		{
			const GSvector2 next = enemy.nextPoint == lane.pointCount
				? core : lane.points[enemy.nextPoint];
			const float distance = std::sqrt(DistanceSquared(enemy.position, next));
			if (distance > travel)
			{
				const float fraction = travel / distance;
				enemy.position.x += (next.x - enemy.position.x) * fraction;
				enemy.position.y += (next.y - enemy.position.y) * fraction;
				return;
			}
			enemy.position = next;
			++enemy.nextPoint;
			travel -= distance;
		}
	}

	void UpdateEnemies(StageRun& run, float deltaSeconds)
	{
		for (StageEnemy& enemy : run.enemies)
		{
			if (enemy.hp <= 0) continue;

			const StageLane& lane = run.definition->lanes[enemy.lane];
			const EnemyStats stats = GetEnemyStats(enemy.kind);
			const bool slowed = run.relays[enemy.lane].activeSeconds > 0.0f &&
				IsWithin(enemy.position, lane.points[lane.relayPoint], RELAY_RANGE);
			AdvanceEnemy(enemy, lane, run.definition->core, stats.speed * deltaSeconds * (slowed ? 0.35f : 1.0f));

			if (IsWithin(enemy.position, run.definition->core, CORE_RADIUS + stats.radius))
			{
				run.coreHp -= stats.coreDamage;
				if (run.coreHp < 0) run.coreHp = 0;
				run.coreHitSeconds = 0.22f;
				enemy.hp = 0;
			}
			else if (IsWithin(enemy.position, run.player.position, stats.radius + 12.0f))
			{
				Player_TakeDamage(run.player, stats.contactDamage);
			}
		}

		for (size_t i = 0; i < run.enemies.size();)
		{
			if (run.enemies[i].hp <= 0)
			{
				run.enemies[i] = run.enemies.back();
				run.enemies.pop_back();
			}
			else
			{
				++i;
			}
		}
	}

	void DrawDisc(GSvector2 position, float radius, const GScolor& color)
	{
		gsDrawCircle2D(&position, 0.0f, 360.0f, radius, 0.0f, 24.0f, &color);
	}

	void DrawRing(GSvector2 position, float radius, const GScolor& color)
	{
		gsDrawCircle2D(&position, 0.0f, 360.0f, radius, radius - 2.0f, 32.0f, &color);
	}

	void DrawTrackSegment(GSvector2 a, GSvector2 b, float width, const GScolor& color)
	{
		const float x = a.x < b.x ? a.x : b.x;
		const float y = a.y < b.y ? a.y : b.y;
		Ui_Rect(x - width / 2.0f, y - width / 2.0f,
			std::fabs(b.x - a.x) + width, std::fabs(b.y - a.y) + width, &color);
	}

	void DrawArena(const StageRun& run)
	{
		const GSrect& bounds = run.definition->arena;
		Ui_Rect(bounds.left, bounds.top, bounds.right - bounds.left, bounds.bottom - bounds.top, &ARENA_COLOR);
		for (float x = bounds.left; x < bounds.right; x += 40.0f)
		{
			Ui_Rect(x, bounds.top, 1.0f, bounds.bottom - bounds.top, &GRID_COLOR);
		}
		for (float y = bounds.top; y < bounds.bottom; y += 40.0f)
		{
			Ui_Rect(bounds.left, y, bounds.right - bounds.left, 1.0f, &GRID_COLOR);
		}

		for (size_t i = 0; i < run.definition->laneCount; ++i)
		{
			const StageLane& lane = run.definition->lanes[i];
			for (size_t j = 1; j <= lane.pointCount; ++j)
			{
				const GSvector2 next = j == lane.pointCount ? run.definition->core : lane.points[j];
				DrawTrackSegment(lane.points[j - 1], next, 16.0f, TRACK_COLOR);
				DrawTrackSegment(lane.points[j - 1], next, 2.0f, TRACK_CENTER);
			}
			DrawDisc(lane.points[0], 14.0f, TRACK_COLOR);
			DrawRing(lane.points[0], 14.0f, DAMAGE_COLOR);
		}
	}

	void DrawRelays(const StageRun& run)
	{
		for (size_t i = 0; i < run.relays.size(); ++i)
		{
			const StageLane& lane = run.definition->lanes[i];
			const StageRelay& relay = run.relays[i];
			const GSvector2 position = lane.points[lane.relayPoint];
			if (relay.activeSeconds > 0.0f)
			{
				const GScolor field = { 0.30f, 1.0f, 0.69f, 0.45f };
				DrawRing(position, RELAY_RANGE, field);
			}
			const GScolor& color = relay.cooldownSeconds <= 0.0f ? READY_COLOR : COLOR_GRAY;
			DrawDisc(position, 12.0f, COLOR_PANEL);
			DrawRing(position, 12.0f, color);
			if (IsWithin(run.player.position, position, RELAY_USE_DISTANCE))
			{
				char hint[16];
				if (relay.cooldownSeconds <= 0.0f)
					std::snprintf(hint, sizeof(hint), "E");
				else
					std::snprintf(hint, sizeof(hint), "%.0f", std::ceil(relay.cooldownSeconds));
				Ui_CenterText(position.x, position.y - 34.0f, 17, hint, &color);
			}
		}
	}

	void DrawCore(const StageRun& run)
	{
		const GSvector2 core = run.definition->core;
		const GScolor& color = run.coreHitSeconds > 0.0f ? DAMAGE_COLOR : COLOR_CYAN;
		DrawDisc(core, CORE_RADIUS + 8.0f, TRACK_COLOR);
		DrawRing(core, CORE_RADIUS + 8.0f, color);
		Ui_Rect(core.x - 16.0f, core.y - 16.0f, 32.0f, 32.0f, &color);
		Ui_Rect(core.x - 8.0f, core.y - 8.0f, 16.0f, 16.0f, &ARENA_COLOR);
		Ui_Rect(core.x - 3.0f, core.y - 3.0f, 6.0f, 6.0f, &COLOR_WHITE);
	}

	void DrawEnemies(const StageRun& run)
	{
		for (const StageEnemy& enemy : run.enemies)
		{
			const EnemyStats stats = GetEnemyStats(enemy.kind);
			DrawDisc(enemy.position, stats.radius, stats.color);
			const float width = stats.radius * 2.0f;
			const float x = enemy.position.x - stats.radius;
			const float y = enemy.position.y - stats.radius - 6.0f;
			Ui_Rect(x, y, width, 3.0f, &ARENA_COLOR);
			Ui_Rect(x, y, width * enemy.hp / stats.hp, 3.0f, &stats.color);
		}
	}

	void DrawAttack(const StageRun& run)
	{
		if (run.attackEffectSeconds <= 0.0f) return;

		for (int i = 0; i <= 12; ++i)
		{
			const float t = i / 12.0f;
			const GSvector2 point = {
				run.attackFrom.x + (run.attackTo.x - run.attackFrom.x) * t,
				run.attackFrom.y + (run.attackTo.y - run.attackFrom.y) * t
			};
			DrawDisc(point, 2.5f, COLOR_CYAN);
		}
		DrawRing(run.attackTo, 19.0f, COLOR_WHITE);
	}

	void DrawHp(float x, const char* label, int hp, int maxHp, const GScolor& color)
	{
		char text[48];
		std::snprintf(text, sizeof(text), "%s  %d / %d", label, hp, maxHp);
		Ui_Text(x, 53.0f, 18, text, &COLOR_WHITE);
		Ui_Rect(x, 78.0f, 242.0f, 6.0f, &COLOR_PANEL);
		Ui_Rect(x, 78.0f, 242.0f * hp / maxHp, 6.0f, &color);
	}

	void DrawHud(const StageRun& run, const char* stageName)
	{
		char text[96];
		const StageWave& wave = CurrentWave(run);
		Ui_CenterText(SCREEN_WIDTH / 2.0f, 15.0f, 24, stageName, &COLOR_CYAN);

		if (run.spawnIndex == 0 && run.spawnTimer > 0.0f)
		{
			std::snprintf(text, sizeof(text), "WAVE %u / %u   開始まで %.0f 秒",
				static_cast<unsigned>(run.waveIndex + 1),
				static_cast<unsigned>(run.definition->waveCount), std::ceil(run.spawnTimer));
		}
		else
		{
			const size_t remaining = wave.spawnCount - run.spawnIndex + run.enemies.size();
			std::snprintf(text, sizeof(text), "WAVE %u / %u   残り %u 体",
				static_cast<unsigned>(run.waveIndex + 1),
				static_cast<unsigned>(run.definition->waveCount), static_cast<unsigned>(remaining));
		}
		Ui_CenterText(SCREEN_WIDTH / 2.0f, 55.0f, 20, text, &COLOR_WHITE);
		DrawHp(44.0f, "PATCH", run.player.hp, run.player.stats.maxHp, READY_COLOR);
		DrawHp(994.0f, "CORE", run.coreHp, run.definition->coreHp, COLOR_CYAN);
		Ui_CenterText(SCREEN_WIDTH / 2.0f, 633.0f, 19, "中央コアを守り、すべてのウェーブをしのげ", &COLOR_WHITE);
		Ui_Guide("WASD／矢印：移動　Space／Z：最寄りの敵を攻撃　E：近くの中継機で減速　ESC：戻る");
	}
}

void StageRun_Begin(StageRun& run, const StageDefinition& definition, PlayerStats stats)
{
	run = {};
	run.definition = &definition;
	run.coreHp = definition.coreHp;
	run.spawnTimer = definition.waves[0].preparationSeconds;
	run.relays.resize(definition.laneCount);
	Player_Reset(run.player, definition.playerSpawn, stats);
}

StageResult StageRun_Update(StageRun& run, float deltaSeconds)
{
	Player_Update(run.player, run.definition->arena, deltaSeconds);
	UpdateRelays(run, deltaSeconds);
	run.attackEffectSeconds -= deltaSeconds;
	run.coreHitSeconds -= deltaSeconds;
	SpawnEnemies(run, deltaSeconds);
	AttackNearestEnemy(run);
	UpdateEnemies(run, deltaSeconds);

	if (run.player.hp == 0 || run.coreHp == 0) return StageResult::Defeat;
	if (run.spawnIndex < CurrentWave(run).spawnCount || !run.enemies.empty()) return StageResult::Playing;
	if (run.waveIndex + 1 == run.definition->waveCount) return StageResult::Clear;

	++run.waveIndex;
	run.spawnIndex = 0;
	run.spawnTimer = CurrentWave(run).preparationSeconds;
	return StageResult::Playing;
}

void StageRun_Draw(const StageRun& run, const char* stageName)
{
	DrawArena(run);
	DrawRelays(run);
	DrawCore(run);
	DrawEnemies(run);
	DrawAttack(run);
	Player_Draw(run.player);
	DrawHud(run, stageName);
}
