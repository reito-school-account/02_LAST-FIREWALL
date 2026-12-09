#include "StageRun.h"

#include "ui.h"
#include "LevelUp.h"
#include <GSgraphics_util.h>
#include <cmath>
#include <cstdio>
#include <random>

// ステージの進行状況を管理する
namespace
{
	constexpr float CORE_RADIUS = 26.0f;
	constexpr float CLEAR_PICKUP_SECONDS = 3.0f;

	const GScolor ARENA_COLOR = { 0.05f, 0.09f, 0.16f, 1.0f };
	const GScolor CORE_BASE_COLOR = { 0.12f, 0.23f, 0.33f, 1.0f };
	const GScolor DAMAGE_COLOR = { 1.0f, 0.32f, 0.42f, 1.0f };
	const GScolor READY_COLOR = { 0.39f, 1.0f, 0.72f, 1.0f };
	const GScolor HUD_BACKGROUND = { 0.035f, 0.065f, 0.12f, 0.82f };
	const GScolor EXPERIENCE_COLOR = { 0.66f, 0.52f, 1.0f, 1.0f };
	const GScolor ASSAULT_COLOR = { 1.0f, 0.66f, 0.24f, 1.0f };

	bool IsEndlessAssaultWave(size_t waveIndex)
	{
		return (waveIndex + 1) % 5 == 0;
	}

	float EndlessHpScale(size_t waveIndex)
	{
		const float w = static_cast<float>(waveIndex);
		return 1.0f + 0.15f * w + 0.015f * w * w;
	}

	float EndlessSpeedScale(size_t waveIndex)
	{
		const float w = static_cast<float>(waveIndex);
		return std::fmin(1.80f, 1.0f + 0.035f * w);
	}

	float EndlessPowerScale(size_t waveIndex)
	{
		const float w = static_cast<float>(waveIndex);
		return 1.0f + 0.08f * w;
	}

	int EnemyScore(EnemyKind kind, size_t waveIndex)
	{
		int base = 100;
		if (kind == EnemyKind::Runner) base = 150;
		else if (kind == EnemyKind::Brute) base = 300;
		const float multiplier = 1.0f + 0.10f * static_cast<float>(waveIndex);
		return static_cast<int>(base * multiplier + 0.5f);
	}

	StageWave BuildEndlessWave(size_t waveIndex)
	{
		static std::mt19937 random{ std::random_device{}() };
		const size_t waveNumber = waveIndex + 1;
		const bool assault = IsEndlessAssaultWave(waveIndex);

		StageWave wave = {};
		wave.preparationSeconds = waveIndex == 0 ? 3.0f : (assault ? 4.5f : 3.5f);

		float interval = 1.05f * std::pow(0.93f, static_cast<float>(waveIndex));
		if (assault) interval *= 0.86f;
		if (interval < 0.16f) interval = 0.16f;
		wave.spawnInterval = interval;

		size_t count = 18 + waveIndex * 6;
		if (assault) count += 8;
		if (count > 200) count = 200;
		wave.spawns.reserve(count);

		float bruteRate = 0.0f;
		float runnerRate = 0.25f;
		if (waveNumber == 1)
		{
			bruteRate = 0.0f;
			runnerRate = 0.25f;
		}
		else if (waveNumber == 2)
		{
			bruteRate = 0.10f;
			runnerRate = 0.35f;
		}
		else
		{
			bruteRate = std::fmin(0.45f, 0.12f + 0.025f * static_cast<float>(waveIndex));
			if (assault) bruteRate = std::fmin(0.55f, bruteRate + 0.12f);
			runnerRate = std::fmin(0.42f, 0.28f + 0.012f * static_cast<float>(waveIndex));
		}

		std::uniform_real_distribution<float> roll(0.0f, 1.0f);
		for (size_t i = 0; i < count; ++i)
		{
			if (assault && i + 3 >= count)
			{
				wave.spawns.push_back(EnemyKind::Brute);
				continue;
			}
			const float r = roll(random);
			if (r < bruteRate) wave.spawns.push_back(EnemyKind::Brute);
			else if (r < bruteRate + runnerRate) wave.spawns.push_back(EnemyKind::Runner);
			else wave.spawns.push_back(EnemyKind::Virus);
		}
		return wave;
	}

	// 敵の位置 a と b の距離の二乗を返す。平方根を取るより高速。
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
		if (run.endless) return run.endlessWave;
		return run.definition->waves[run.waveIndex % run.definition->waves.size()];
	}

	bool IsFinalWave(const StageRun& run)
	{
		return !run.endless && run.waveIndex + 1 == run.definition->waves.size();
	}

	bool IsWaveFinished(const StageRun& run)
	{
		return run.spawnIndex == CurrentWave(run).spawns.size() && run.enemies.empty();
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
		const float hpScale = run.endless ? EndlessHpScale(run.waveIndex) : 1.0f;
		const float speedScale = run.endless ? EndlessSpeedScale(run.waveIndex) : 1.0f;
		const float powerScale = run.endless ? EndlessPowerScale(run.waveIndex) : 1.0f;
		while (run.spawnIndex < wave.spawns.size() && run.spawnTimer <= 0.0f)
		{
			const EnemyKind kind = wave.spawns[run.spawnIndex++];
			const EnemyStats stats = Enemy_GetStats(kind);
			const GSvector2 position = RandomSpawnPosition(run.arena, stats.radius);
			int maxHp = static_cast<int>(stats.hp * hpScale + 0.5f);
			if (maxHp < 1) maxHp = 1;
			StageEnemy enemy = {};
			enemy.position = position;
			enemy.kind = kind;
			enemy.hp = maxHp;
			enemy.maxHp = maxHp;
			enemy.speedScale = speedScale;
			enemy.powerScale = powerScale;
			run.enemies.push_back(enemy);
			run.spawnTimer += wave.spawnInterval;
		}
	}

	// プレイヤーの攻撃。一定間隔で、マウスカーソルの向きの目の前を扇形に切りつける。
	// 敵がいなくても振り、範囲に入った敵すべてに当たる。
	void AttackInFront(StageRun& run)
	{
		if (!Player_CanAttack(run.player)) return;

		const int power = Player_AttackPower(run.player);
		for (StageEnemy& enemy : run.enemies)
		{
			if (enemy.hp <= 0) continue;
			const float radius = Enemy_GetStats(enemy.kind).radius;
			if (!Player_IsInAttackArc(run.player, enemy.position, radius)) continue;

			int damage = static_cast<int>(power * enemy.damageTakenScale + 0.5f);
			if (damage < 1) damage = 1;
			enemy.hp -= damage;
		}
		run.attackFrom = run.player.position;
		run.attackDirection = run.player.facing;
		run.attackEffectSeconds = 0.14f;
		Player_OnAttack(run.player);
	}

	void CollectExperienceDrops(StageRun& run)
	{
		const int previousLevel = run.player.experience / PLAYER_EXP_PER_LEVEL;
		for (size_t i = 0; i < run.experienceDrops.size();)
		{
			if (!IsWithin(run.experienceDrops[i], run.player.position, Player_PickupRadius(run.player)))
			{
				++i;
				continue;
			}

			run.player.experience += PLAYER_EXP_PER_KILL;
			run.experienceDrops[i] = run.experienceDrops.back();
			run.experienceDrops.pop_back();
		}
		const int levelsGained = run.player.experience / PLAYER_EXP_PER_LEVEL - previousLevel;
		LevelUp_Grant(run.levelUp, levelsGained, run.player, run.observers);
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

	int ScaledDamage(int base, float scale)
	{
		const int damage = static_cast<int>(base * scale + 0.5f);
		return damage < 1 ? 1 : damage;
	}

	void KeepInArena(StageEnemy& enemy, const GSrect& arena)
	{
		if (enemy.position.x < arena.left) enemy.position.x = arena.left;
		if (enemy.position.x > arena.right) enemy.position.x = arena.right;
		if (enemy.position.y < arena.top) enemy.position.y = arena.top;
		if (enemy.position.y > arena.bottom) enemy.position.y = arena.bottom;
	}

	void UpdateEnemies(StageRun& run, float deltaSeconds)
	{
		// ダミーが生きている間は、すべての敵がコアよりダミーを狙う。
		PlacedObserver* decoy = ObserverManager_FindDecoy(run.observers);
		const float knockDecay = std::exp(-ENEMY_KNOCKBACK_DECAY * deltaSeconds);

		for (StageEnemy& enemy : run.enemies)
		{
			if (enemy.hp <= 0) continue;

			const EnemyStats stats = Enemy_GetStats(enemy.kind);

			float slow = enemy.fieldSlowScale;
			if (enemy.hitSlowSeconds > 0.0f)
			{
				enemy.hitSlowSeconds -= deltaSeconds;
				slow = std::fmin(slow, enemy.hitSlowScale);
			}
			AdvanceEnemy(enemy, decoy != nullptr ? decoy->position : run.core,
				stats.speed * enemy.speedScale * slow * deltaSeconds);

			enemy.position.x += enemy.knockVelocity.x * deltaSeconds;
			enemy.position.y += enemy.knockVelocity.y * deltaSeconds;
			enemy.knockVelocity.x *= knockDecay;
			enemy.knockVelocity.y *= knockDecay;
			KeepInArena(enemy, run.arena);

			const float damageScale = enemy.attackScale * enemy.powerScale;
			if (decoy != nullptr && IsWithin(enemy.position, decoy->position, OBSERVER_RADIUS + stats.radius))
			{
				Observer_DamageDecoy(*decoy, static_cast<float>(ScaledDamage(stats.coreDamage, damageScale)));
				enemy.hp = 0;
				enemy.reachedTarget = true;
				if (decoy->hp <= 0.0f) decoy = ObserverManager_FindDecoy(run.observers);
			}
			else if (IsWithin(enemy.position, run.core, CORE_RADIUS + stats.radius))
			{
				run.coreHp -= ScaledDamage(stats.coreDamage, damageScale);
				if (run.coreHp < 0) run.coreHp = 0;
				run.coreHitSeconds = 0.22f;
				enemy.hp = 0;
				enemy.reachedTarget = true;
			}
			else if (IsWithin(enemy.position, run.player.position, stats.radius + PLAYER_COLLISION_RADIUS))
			{
				Player_TakeDamage(run.player, ScaledDamage(stats.contactDamage, damageScale));
			}
		}
	}

	// 倒された敵をまとめて片づける。ここでだけ撃破の報酬（経験値・キラードレイン）を与える。
	void ReapEnemies(StageRun& run)
	{
		const int playerDrain = Buff_PlayerDrain(run.player.buffLevel[BUFF_DRAIN_PLAYER]);
		const int coreDrain = Buff_CoreDrain(run.player.buffLevel[BUFF_DRAIN_CORE]);

		for (size_t i = 0; i < run.enemies.size();)
		{
			const StageEnemy enemy = run.enemies[i];
			if (enemy.hp > 0)
			{
				++i;
				continue;
			}

			if (!enemy.reachedTarget)
			{
				++run.kills;
				if (run.endless)
				{
					run.score += EnemyScore(enemy.kind, run.waveIndex);
				}
				run.experienceDrops.push_back(enemy.position);
				Player_Heal(run.player, playerDrain);
				if (run.coreHp > 0)
				{
					run.coreHp += coreDrain;
					if (run.coreHp > run.coreMaxHp) run.coreHp = run.coreMaxHp;
				}
			}
			run.enemies[i] = run.enemies.back();
			run.enemies.pop_back();
		}
	}

	// コア防御バフでコアの最大HPが増えたら、増えたぶんを現在のHPにも足す。
	void SyncCoreMaxHp(StageRun& run)
	{
		const int maxHp = static_cast<int>(run.definition->coreHp *
			Buff_CoreHpScale(run.player.buffLevel[BUFF_CORE_DEFENSE]) + 0.5f);
		if (maxHp <= run.coreMaxHp) return;
		run.coreHp += maxHp - run.coreMaxHp;
		run.coreMaxHp = maxHp;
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
			const EnemyStats stats = Enemy_GetStats(enemy.kind);
			DrawDisc(enemy.position, stats.radius, stats.color);
			const float width = stats.radius * 2.0f;
			const float x = enemy.position.x - stats.radius;
			const float y = enemy.position.y - stats.radius - 6.0f;
			const int maxHp = enemy.maxHp > 0 ? enemy.maxHp : stats.hp;
			Ui_Rect(x, y, width, 3.0f, &ARENA_COLOR);
			Ui_Rect(x, y, width * enemy.hp / maxHp, 3.0f, &stats.color);
		}
	}

	// 前方攻撃の扇形。外側の弧と、両端への線を点で描く。
	void DrawAttack(const StageRun& run)
	{
		if (run.attackEffectSeconds <= 0.0f) return;

		const float halfArc = PLAYER_ATTACK_ARC_DEGREES * 0.5f * 3.14159265f / 180.0f;
		const float baseAngle = std::atan2(run.attackDirection.y, run.attackDirection.x);
		const GScolor edge = { 0.30f, 0.90f, 1.0f, 0.55f };
		const int steps = 16;

		for (int i = 0; i <= steps; ++i)
		{
			const float angle = baseAngle - halfArc + (halfArc * 2.0f) * i / steps;
			for (int ring = 0; ring < 3; ++ring)
			{
				const float distance = PLAYER_ATTACK_RANGE * (1.0f - 0.18f * ring);
				const GSvector2 point = {
					run.attackFrom.x + std::cos(angle) * distance,
					run.attackFrom.y + std::sin(angle) * distance
				};
				DrawDisc(point, ring == 0 ? 3.5f : 2.0f, ring == 0 ? COLOR_WHITE : edge);
			}
		}
		for (int side = 0; side < 2; ++side)
		{
			const float angle = baseAngle + (side == 0 ? -halfArc : halfArc);
			for (int i = 1; i <= 6; ++i)
			{
				const float distance = PLAYER_ATTACK_RANGE * i / 6.0f;
				const GSvector2 point = {
					run.attackFrom.x + std::cos(angle) * distance,
					run.attackFrom.y + std::sin(angle) * distance
				};
				DrawDisc(point, 2.0f, edge);
			}
		}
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

	// 取ったバフとオブザーバーのレベル一覧。
	void DrawLoadout(const StageRun& run, float scale, float margin, float top)
	{
		const int size = static_cast<int>(13.0f * scale) + 1;
		const float lineHeight = 17.0f * scale;
		const GScolor buffColor = { 0.62f, 1.0f, 0.72f, 1.0f };
		char text[64];

		int lines = 0;
		for (int kind = 0; kind < BUFF_COUNT; ++kind)
		{
			if (run.player.buffLevel[kind] > 0) ++lines;
		}
		lines += static_cast<int>(run.observers.units.size());
		const int fit = static_cast<int>((run.arena.bottom - margin - top - 8.0f * scale) / lineHeight);
		if (lines > fit) lines = fit;
		if (lines <= 0) return;

		Ui_Rect(margin, top, 200.0f * scale, lines * lineHeight + 8.0f * scale, &HUD_BACKGROUND);
		float y = top + 4.0f * scale;
		int drawn = 0;
		for (int kind = 0; kind < BUFF_COUNT && drawn < lines; ++kind)
		{
			if (run.player.buffLevel[kind] == 0) continue;
			std::snprintf(text, sizeof(text), "%s  Lv%d", Buff_Name(kind), run.player.buffLevel[kind]);
			Ui_Text(margin + 8.0f * scale, y, size, text, &buffColor);
			y += lineHeight;
			++drawn;
		}
		for (const PlacedObserver& unit : run.observers.units)
		{
			if (drawn >= lines) break;
			std::snprintf(text, sizeof(text), "%s  Lv%d", Observer_Name(unit.kind), unit.level);
			Ui_Text(margin + 8.0f * scale, y, size, text, &COLOR_WHITE);
			y += lineHeight;
			++drawn;
		}
	}

	// オーバークロックの状態。待機中・発動中・反動中・使用済み。
	void DrawOverclock(const StageRun& run, float scale, float margin)
	{
		const Player& player = run.player;
		const float width = 200.0f * scale;
		const float x = run.arena.right - margin - width;
		const float y = run.arena.bottom - 110.0f * scale;
		const int size = static_cast<int>(15.0f * scale) + 1;
		const GScolor active = { 1.0f, 0.62f, 0.18f, 1.0f };
		const GScolor recoil = { 0.66f, 0.46f, 0.86f, 1.0f };
		char text[64];

		Ui_Rect(x, y, width, 60.0f * scale, &HUD_BACKGROUND);
		if (player.overclockSeconds > 0.0f)
		{
			std::snprintf(text, sizeof(text), "OVERCLOCK  %.0f 秒", std::ceil(player.overclockSeconds));
			Ui_Text(x + 10.0f * scale, y + 8.0f * scale, size, text, &active);
			DrawMeter(x + 10.0f * scale, y + 38.0f * scale, width - 20.0f * scale, 8.0f * scale,
				static_cast<int>(player.overclockSeconds * 10.0f), static_cast<int>(OVERCLOCK_SECONDS * 10.0f), active);
		}
		else if (player.debuffSeconds > 0.0f)
		{
			std::snprintf(text, sizeof(text), "反動  %.0f 秒", std::ceil(player.debuffSeconds));
			Ui_Text(x + 10.0f * scale, y + 8.0f * scale, size, text, &recoil);
			DrawMeter(x + 10.0f * scale, y + 38.0f * scale, width - 20.0f * scale, 8.0f * scale,
				static_cast<int>(player.debuffSeconds * 10.0f), static_cast<int>(OVERCLOCK_DEBUFF_SECONDS * 10.0f), recoil);
		}
		else if (Player_IsOverclockReady(player))
		{
			Ui_Text(x + 10.0f * scale, y + 8.0f * scale, size, "OVERCLOCK 待機中", &COLOR_CYAN);
			Ui_Text(x + 10.0f * scale, y + 34.0f * scale, static_cast<int>(13.0f * scale) + 1,
				run.endless ? "Shift：発動（5WAVE毎に回復）" : "Shift：発動（1回のみ）", &COLOR_WHITE);
		}
		else
		{
			Ui_Text(x + 10.0f * scale, y + 8.0f * scale, size, "OVERCLOCK 使用済み", &COLOR_GRAY);
		}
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
		const bool assaultWave = run.endless && IsEndlessAssaultWave(run.waveIndex);
		if (run.endless)
		{
			if (assaultWave) std::snprintf(text, sizeof(text), "WAVE %zu [強襲]", run.waveIndex + 1);
			else std::snprintf(text, sizeof(text), "WAVE %zu", run.waveIndex + 1);
		}
		else
		{
			std::snprintf(text, sizeof(text), "WAVE %zu / %zu", run.waveIndex + 1, run.definition->waves.size());
		}
		Ui_CenterText(waveCenter, margin + 4.0f * scale, static_cast<int>(19.0f * scale) + 1, text,
			assaultWave ? &ASSAULT_COLOR : &COLOR_CYAN);
		const StageWave& wave = CurrentWave(run);
		if (run.spawnIndex == 0 && run.spawnTimer > 0.0f)
		{
			std::snprintf(text, sizeof(text), "開始まで %.0f 秒", std::ceil(run.spawnTimer));
		}
		else if (IsFinalWave(run) && IsWaveFinished(run))
		{
			std::snprintf(text, sizeof(text), "ステージクリア　終了まで残り %.0f 秒", std::ceil(run.clearPickupSeconds));
		}
		else
		{
			const size_t remaining = wave.spawns.size() - run.spawnIndex + run.enemies.size();
			std::snprintf(text, sizeof(text), "残り %u 体", static_cast<unsigned>(remaining));
		}
		Ui_CenterText(waveCenter, margin + 27.0f * scale, bodySize, text, &COLOR_WHITE);

		if (run.endless)
		{
			const float scoreY = margin + 56.0f * scale;
			const int smallSize = static_cast<int>(13.0f * scale) + 1;
			const int displayBest = run.score > run.bestScore ? run.score : run.bestScore;
			const int totalSec = static_cast<int>(run.elapsedSeconds);
			Ui_Rect(waveX, scoreY, waveWidth, 64.0f * scale, &HUD_BACKGROUND);
			std::snprintf(text, sizeof(text), "SCORE  %d", run.score);
			Ui_Text(waveX + 10.0f * scale, scoreY + 6.0f * scale, bodySize, text,
				run.score > run.bestScore && run.bestScore > 0 ? &ASSAULT_COLOR : &COLOR_CYAN);
			std::snprintf(text, sizeof(text), "BEST   %d", displayBest);
			Ui_Text(waveX + 10.0f * scale, scoreY + 26.0f * scale, smallSize, text, &COLOR_WHITE);
			std::snprintf(text, sizeof(text), "撃破 %d   %02d:%02d", run.kills, totalSec / 60, totalSec % 60);
			Ui_Text(waveX + 10.0f * scale, scoreY + 44.0f * scale, smallSize, text, &COLOR_GRAY);
		}

		if (run.noticeSeconds > 0.0f && run.noticeText[0] != '\0')
		{
			const float bannerW = 420.0f * scale;
			const float bannerY = margin + 62.0f * scale;
			Ui_Rect(centerX - bannerW * 0.5f, bannerY, bannerW, 34.0f * scale, &HUD_BACKGROUND);
			Ui_CenterText(centerX, bannerY + 7.0f * scale, static_cast<int>(17.0f * scale) + 1,
				run.noticeText, &ASSAULT_COLOR);
		}

		const float hpY = height - 110.0f * scale;
		Ui_Rect(centerX - 186.0f * scale, hpY, 372.0f * scale, 78.0f * scale, &HUD_BACKGROUND);
		DrawHp(centerX, hpY + 5.0f * scale, scale, "中央コア", run.coreHp, run.coreMaxHp, COLOR_CYAN);
		DrawHp(centerX, hpY + 40.0f * scale, scale, PLAYER_NAME, run.player.hp, run.player.stats.maxHp, READY_COLOR);
		Ui_CenterText(centerX, height - 26.0f * scale, bodySize,
			"WASD／矢印：移動　マウス：向き（攻撃は自動）　Shift：オーバークロック　ESC：戻る", &COLOR_WHITE);
		DrawLoadout(run, scale, margin, margin + 54.0f * scale + bodySize + 10.0f * scale);
		DrawOverclock(run, scale, margin);
	}
}

void StageRun_Begin(StageRun& run, const StageDefinition& definition, PlayerStats stats, bool endless, int bestScore)
{
	run = {};
	run.definition = &definition;
	run.endless = endless;
	run.arena = definition.arena;
	run.core = definition.core;
	run.coreHp = definition.coreHp;
	run.coreMaxHp = definition.coreHp;
	run.bestScore = bestScore;
	run.clearPickupSeconds = CLEAR_PICKUP_SECONDS;
	if (endless)
	{
		run.endlessWave = BuildEndlessWave(0);
		run.spawnTimer = run.endlessWave.preparationSeconds;
	}
	else
	{
		run.spawnTimer = definition.waves[0].preparationSeconds;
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
	for (StageEnemy& enemy : run.enemies) resizePosition(enemy.position);
	for (GSvector2& position : run.experienceDrops) resizePosition(position);
	for (PlacedObserver& unit : run.observers.units)
	{
		resizePosition(unit.position);
		resizePosition(unit.aimTo);
		resizePosition(unit.pulseCenter);
	}
	if (run.attackEffectSeconds > 0.0f)
	{
		resizePosition(run.attackFrom);
	}
	run.arena = { 0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height) };
}

StageResult StageRun_Update(StageRun& run, float deltaSeconds)
{
	// 強化フェーズ中は戦場を止めて、候補選びと配置だけを進める。
	if (run.levelUp.phase != LevelUpPhase::Inactive)
	{
		LevelUp_Update(run.levelUp, run.player, run.observers, run.arena, run.core);
		SyncCoreMaxHp(run);
		return StageResult::Playing;
	}

	Player_Update(run.player, run.arena, deltaSeconds);
	CollectExperienceDrops(run);
	if (run.levelUp.phase != LevelUpPhase::Inactive) return StageResult::Playing;

	run.elapsedSeconds += deltaSeconds;
	run.attackEffectSeconds -= deltaSeconds;
	run.coreHitSeconds -= deltaSeconds;
	if (run.noticeSeconds > 0.0f) run.noticeSeconds -= deltaSeconds;
	ObserverManager_Update(run.observers, run.enemies, run.player, run.core, run.coreHp, run.coreMaxHp, deltaSeconds);
	SpawnEnemies(run, deltaSeconds);
	AttackInFront(run);
	UpdateEnemies(run, deltaSeconds);
	ReapEnemies(run);

	if (run.player.hp == 0 || run.coreHp == 0) return StageResult::Defeat;
	if (!IsWaveFinished(run)) return StageResult::Playing;
	if (IsFinalWave(run))
	{
		// 最後の敵を倒した直後も、落ちた経験値を拾えるようにする。
		run.clearPickupSeconds -= deltaSeconds;
		return run.experienceDrops.empty() || run.clearPickupSeconds <= 0.0f
			? StageResult::Clear : StageResult::Playing;
	}

	if (run.endless)
	{
		const size_t clearedWave = run.waveIndex + 1;
		const bool clearedAssault = IsEndlessAssaultWave(run.waveIndex);
		const int bonus = static_cast<int>(500 * clearedWave * (clearedAssault ? 2 : 1));
		run.score += bonus;
		if (clearedAssault)
		{
			run.player.overclockUsed = false;
			Player_Heal(run.player, static_cast<int>(run.player.stats.maxHp * 0.20f + 0.5f));
			if (run.coreHp > 0)
			{
				run.coreHp += static_cast<int>(run.coreMaxHp * 0.20f + 0.5f);
				if (run.coreHp > run.coreMaxHp) run.coreHp = run.coreMaxHp;
			}
			std::snprintf(run.noticeText, sizeof(run.noticeText),
				"強襲WAVE突破! +%d  OC回復＆HP回復", bonus);
			run.noticeSeconds = 3.5f;
		}
		else
		{
			std::snprintf(run.noticeText, sizeof(run.noticeText),
				"WAVE %zu CLEAR!  BONUS +%d", clearedWave, bonus);
			run.noticeSeconds = 2.4f;
		}
	}

	++run.waveIndex;
	if (run.endless)
	{
		run.endlessWave = BuildEndlessWave(run.waveIndex);
	}
	run.spawnIndex = 0;
	run.spawnTimer = CurrentWave(run).preparationSeconds;
	return StageResult::Playing;
}

void StageRun_Draw(const StageRun& run, const char* stageName)
{
	DrawArena(run);
	DrawCore(run);
	ObserverManager_Draw(run.observers);
	DrawExperienceDrops(run);
	DrawEnemies(run);
	DrawAttack(run);
	Player_Draw(run.player);
	DrawHud(run, stageName);
	LevelUp_Draw(run.levelUp, run.player, run.observers, run.arena);
}
