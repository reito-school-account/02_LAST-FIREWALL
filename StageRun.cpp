#include "StageRun.h"

#include "ui.h"
#include <GSgraphics_util.h>
#include <cmath>
#include <cstdio>
#include <random>

namespace
{
	constexpr float RELAY_RANGE = 96.0f;
	constexpr float RELAY_USE_DISTANCE = 45.0f;
	constexpr float CORE_RADIUS = 26.0f;
	constexpr float CLEAR_PICKUP_SECONDS = 3.0f;

	const GScolor ARENA_COLOR = { 0.05f, 0.09f, 0.16f, 1.0f };
	const GScolor CORE_BASE_COLOR = { 0.12f, 0.23f, 0.33f, 1.0f };
	const GScolor DAMAGE_COLOR = { 1.0f, 0.32f, 0.42f, 1.0f };
	const GScolor READY_COLOR = { 0.39f, 1.0f, 0.72f, 1.0f };
	const GScolor HUD_BACKGROUND = { 0.035f, 0.065f, 0.12f, 0.82f };
	const GScolor EXPERIENCE_COLOR = { 0.66f, 0.52f, 1.0f, 1.0f };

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
		return run.definition->waves[run.waveIndex % run.definition->waveCount];
	}

	bool IsFinalWave(const StageRun& run)
	{
		return !run.endless && run.waveIndex + 1 == run.definition->waveCount;
	}

	bool IsWaveFinished(const StageRun& run)
	{
		return run.spawnIndex == CurrentWave(run).spawnCount && run.enemies.empty();
	}

	GSvector2 RandomSpawnPosition(const GSrect& arena, float enemyRadius)
	{
		static std::mt19937 random{ std::random_device{}() };
		const float insetX = std::fmin(enemyRadius, (arena.right - arena.left) * 0.5f);
		const float insetY = std::fmin(enemyRadius, (arena.bottom - arena.top) * 0.5f);
		const float left = arena.left + insetX;
		const float right = arena.right - insetX;
		const float top = arena.top + insetY;
		const float bottom = arena.bottom - insetY;
		const float width = right - left;
		const float height = bottom - top;

		// Sample a distance around the perimeter, so longer edges get more spawn positions.
		std::uniform_real_distribution<float> perimeter(0.0f, 2.0f * (width + height));
		float offset = perimeter(random);
		if (offset < width) return { left + offset, top };
		offset -= width;
		if (offset < height) return { right, top + offset };
		offset -= height;
		if (offset < width) return { right - offset, bottom };
		return { left, bottom - (offset - width) };
	}

	void SpawnEnemies(StageRun& run, float deltaSeconds)
	{
		const StageWave& wave = CurrentWave(run);
		run.spawnTimer -= deltaSeconds;
		while (run.spawnIndex < wave.spawnCount && run.spawnTimer <= 0.0f)
		{
			const EnemyKind kind = wave.spawns[run.spawnIndex++];
			const EnemyStats stats = GetEnemyStats(kind);
			const GSvector2 position = RandomSpawnPosition(run.arena, stats.radius);
			run.enemies.push_back({ position, kind, stats.hp });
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

			const float distance = DistanceSquared(run.player.position, relay.position);
			if (distance <= closest)
			{
				selected = i;
				closest = distance;
			}
		}
		if (selected < run.relays.size())
		{
			run.relays[selected].activeSeconds = 4.0f;
			run.relays[selected].cooldownSeconds = 9.0f;
		}
	}

	void AttackNearestEnemy(StageRun& run)
	{
		if (!Player_WantsToAttack(run.player)) return;
		float closest = PLAYER_ATTACK_RANGE * PLAYER_ATTACK_RANGE;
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
		if (target->hp <= 0)
		{
			run.experienceDrops.push_back(target->position);
		}
		run.attackFrom = run.player.position;
		run.attackTo = target->position;
		run.attackEffectSeconds = 0.10f;
		Player_OnAttack(run.player);
	}

	void CollectExperienceDrops(StageRun& run)
	{
		const int previousLevel = run.player.experience / PLAYER_EXP_PER_LEVEL;
		for (size_t i = 0; i < run.experienceDrops.size();)
		{
			if (!IsWithin(run.experienceDrops[i], run.player.position, PLAYER_EXP_PICKUP_RADIUS))
			{
				++i;
				continue;
			}

			run.player.experience += PLAYER_EXP_PER_KILL;
			run.experienceDrops[i] = run.experienceDrops.back();
			run.experienceDrops.pop_back();
		}
		const int levelsGained = run.player.experience / PLAYER_EXP_PER_LEVEL - previousLevel;
		TowerManager_GrantPlacements(run.towers, levelsGained);
	}

	bool IsSlowedByRelay(const StageRun& run, GSvector2 position)
	{
		for (const StageRelay& relay : run.relays)
		{
			if (relay.activeSeconds > 0.0f && IsWithin(position, relay.position, RELAY_RANGE))
			{
				return true;
			}
		}
		return false;
	}

	void AdvanceEnemy(StageEnemy& enemy, GSvector2 core, float travel)
	{
		const float distance = std::sqrt(DistanceSquared(enemy.position, core));
		if (distance <= travel)
		{
			enemy.position = core;
			return;
		}

		const float fraction = travel / distance;
		enemy.position.x += (core.x - enemy.position.x) * fraction;
		enemy.position.y += (core.y - enemy.position.y) * fraction;
	}

	void UpdateEnemies(StageRun& run, float deltaSeconds)
	{
		for (StageEnemy& enemy : run.enemies)
		{
			if (enemy.hp <= 0) continue;

			const EnemyStats stats = GetEnemyStats(enemy.kind);
			const float speed = IsSlowedByRelay(run, enemy.position) ? stats.speed * 0.35f : stats.speed;
			AdvanceEnemy(enemy, run.core, speed * deltaSeconds);

			if (IsWithin(enemy.position, run.core, CORE_RADIUS + stats.radius))
			{
				run.coreHp -= stats.coreDamage;
				if (run.coreHp < 0) run.coreHp = 0;
				run.coreHitSeconds = 0.22f;
				enemy.hp = 0;
			}
			else if (IsWithin(enemy.position, run.player.position, stats.radius + PLAYER_COLLISION_RADIUS))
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

	void DrawExperienceDrops(const StageRun& run)
	{
		const GScolor glow = { 0.66f, 0.52f, 1.0f, 0.25f };
		for (const GSvector2 position : run.experienceDrops)
		{
			DrawDisc(position, 10.0f, glow);
			DrawDisc(position, 5.0f, EXPERIENCE_COLOR);
			DrawDisc(position, 2.0f, COLOR_WHITE);
		}
	}

	void DrawArena(const StageRun& run)
	{
		const GSrect& bounds = run.arena;
		Ui_Rect(bounds.left, bounds.top, bounds.right - bounds.left, bounds.bottom - bounds.top, &ARENA_COLOR);
	}

	void DrawRelays(const StageRun& run)
	{
		for (const StageRelay& relay : run.relays)
		{
			const GSvector2 position = relay.position;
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
		const GSvector2 core = run.core;
		const GScolor& color = run.coreHitSeconds > 0.0f ? DAMAGE_COLOR : COLOR_CYAN;
		DrawDisc(core, CORE_RADIUS + 8.0f, CORE_BASE_COLOR);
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

	void DrawMeter(float x, float y, float width, float height, int amount, int capacity, const GScolor& color)
	{
		Ui_Rect(x, y, width, height, &COLOR_PANEL);
		if (amount > 0)
		{
			Ui_Rect(x, y, width * amount / capacity, height, &color);
		}
	}

	void DrawHp(float centerX, float y, float scale, const char* label, int hp, int maxHp, const GScolor& color)
	{
		char text[48];
		std::snprintf(text, sizeof(text), "%s  %d / %d", label, hp, maxHp);
		Ui_CenterText(centerX, y, static_cast<int>(16.0f * scale) + 1, text, &COLOR_WHITE);
		DrawMeter(centerX - 174.0f * scale, y + 22.0f * scale,
			348.0f * scale, 7.0f * scale, hp, maxHp, color);
	}

	void DrawHud(const StageRun& run, const char* stageName)
	{
		const float width = run.arena.right;
		const float height = run.arena.bottom;
		const float scale = std::fmin(1.0f, std::fmin(width / 840.0f, height / 450.0f));
		const float margin = 16.0f * scale;
		const float centerX = width / 2.0f;
		const int bodySize = static_cast<int>(15.0f * scale) + 1;
		char text[96];

		const float waveWidth = 188.0f * scale;
		const float waveX = width - margin - waveWidth;
		const float waveCenter = waveX + waveWidth / 2.0f;
		const float expWidth = waveX - margin * 2.0f;
		const int level = 1 + run.player.experience / PLAYER_EXP_PER_LEVEL;
		const int experience = run.player.experience % PLAYER_EXP_PER_LEVEL;
		Ui_Rect(margin, margin, expWidth, 50.0f * scale, &HUD_BACKGROUND);
		std::snprintf(text, sizeof(text), "Lv %d   EXP %d / %d", level, experience, PLAYER_EXP_PER_LEVEL);
		Ui_Text(margin + 10.0f * scale, margin + 6.0f * scale, bodySize, text, &COLOR_WHITE);
		DrawMeter(margin + 10.0f * scale, margin + 30.0f * scale, expWidth - 20.0f * scale,
			10.0f * scale, experience, PLAYER_EXP_PER_LEVEL, EXPERIENCE_COLOR);
		Ui_Text(margin, margin + 54.0f * scale, bodySize, stageName, &COLOR_WHITE);

		Ui_Rect(waveX, margin, waveWidth, 50.0f * scale, &HUD_BACKGROUND);
		if (run.endless)
		{
			std::snprintf(text, sizeof(text), "WAVE %zu", run.waveIndex + 1);
		}
		else
		{
			std::snprintf(text, sizeof(text), "WAVE %zu / %zu", run.waveIndex + 1, run.definition->waveCount);
		}
		Ui_CenterText(waveCenter, margin + 4.0f * scale, static_cast<int>(19.0f * scale) + 1, text, &COLOR_CYAN);
		const StageWave& wave = CurrentWave(run);
		if (run.spawnIndex == 0 && run.spawnTimer > 0.0f)
		{
			std::snprintf(text, sizeof(text), "開始まで %.0f 秒", std::ceil(run.spawnTimer));
		}
		else if (IsFinalWave(run) && IsWaveFinished(run))
		{
			std::snprintf(text, sizeof(text), "経験値回収　残り %.0f 秒", std::ceil(run.clearPickupSeconds));
		}
		else
		{
			const size_t remaining = wave.spawnCount - run.spawnIndex + run.enemies.size();
			std::snprintf(text, sizeof(text), "残り %u 体", static_cast<unsigned>(remaining));
		}
		Ui_CenterText(waveCenter, margin + 27.0f * scale, bodySize, text, &COLOR_WHITE);

		const float hpY = height - 110.0f * scale;
		Ui_Rect(centerX - 186.0f * scale, hpY, 372.0f * scale, 78.0f * scale, &HUD_BACKGROUND);
		DrawHp(centerX, hpY + 5.0f * scale, scale, "中央コア", run.coreHp, run.definition->coreHp, COLOR_CYAN);
		DrawHp(centerX, hpY + 40.0f * scale, scale, PLAYER_NAME, run.player.hp, run.player.stats.maxHp, READY_COLOR);
		Ui_CenterText(centerX, height - 26.0f * scale, bodySize,
			"WASD／矢印：移動　Space／Z：攻撃　E：中継機　ESC：戻る", &COLOR_WHITE);
	}
}

void StageRun_Begin(StageRun& run, const StageDefinition& definition, PlayerStats stats, bool endless)
{
	run = {};
	run.definition = &definition;
	run.endless = endless;
	run.arena = definition.arena;
	run.core = definition.core;
	run.coreHp = definition.coreHp;
	run.clearPickupSeconds = CLEAR_PICKUP_SECONDS;
	run.spawnTimer = definition.waves[0].preparationSeconds;
	run.relays.resize(definition.relayCount);
	for (size_t i = 0; i < run.relays.size(); ++i)
	{
		run.relays[i].position = definition.relayPositions[i];
	}
	Player_Reset(run.player, definition.playerSpawn, stats);
}

void StageRun_Resize(StageRun& run, int width, int height)
{
	const GSrect previous = run.arena;
	const float scaleX = width / (previous.right - previous.left);
	const float scaleY = height / (previous.bottom - previous.top);
	const auto resizePosition = [&](GSvector2& point)
	{
		point.x = (point.x - previous.left) * scaleX;
		point.y = (point.y - previous.top) * scaleY;
	};

	resizePosition(run.core);
	resizePosition(run.player.position);
	for (StageRelay& relay : run.relays) resizePosition(relay.position);
	for (StageEnemy& enemy : run.enemies) resizePosition(enemy.position);
	for (GSvector2& position : run.experienceDrops) resizePosition(position);
	for (TowerPlacementRequest& request : run.towers.placementRequests) resizePosition(request.position);
	if (run.attackEffectSeconds > 0.0f)
	{
		resizePosition(run.attackFrom);
		resizePosition(run.attackTo);
	}
	run.arena = { 0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height) };
}

StageResult StageRun_Update(StageRun& run, float deltaSeconds)
{
	if (run.towers.phase != TowerBuildPhase::Inactive)
	{
		TowerManager_UpdateBuild(run.towers, run.arena);
		return StageResult::Playing;
	}

	Player_Update(run.player, run.arena, deltaSeconds);
	CollectExperienceDrops(run);
	if (run.towers.phase != TowerBuildPhase::Inactive) return StageResult::Playing;

	UpdateRelays(run, deltaSeconds);
	run.attackEffectSeconds -= deltaSeconds;
	run.coreHitSeconds -= deltaSeconds;
	SpawnEnemies(run, deltaSeconds);
	AttackNearestEnemy(run);
	UpdateEnemies(run, deltaSeconds);

	if (run.player.hp == 0 || run.coreHp == 0) return StageResult::Defeat;
	if (!IsWaveFinished(run)) return StageResult::Playing;
	if (IsFinalWave(run))
	{
		// 最後の敵を倒した直後も、落ちた経験値を拾えるようにする。
		run.clearPickupSeconds -= deltaSeconds;
		return run.experienceDrops.empty() || run.clearPickupSeconds <= 0.0f
			? StageResult::Clear : StageResult::Playing;
	}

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
	DrawExperienceDrops(run);
	DrawEnemies(run);
	DrawAttack(run);
	Player_Draw(run.player);
	DrawHud(run, stageName);
	TowerManager_DrawBuild(run.towers, run.arena);
}
