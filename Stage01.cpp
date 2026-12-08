#include "Stage01.h"
#include "ui.h"

namespace
{
	const GSvector2 RELAY_POSITIONS[] = {
		{ 640, 211 }, { 800, 365 }, { 640, 501 }, { 480, 365 }
	};

	constexpr EnemyKind V = EnemyKind::Virus;
	constexpr EnemyKind R = EnemyKind::Runner;
	constexpr EnemyKind B = EnemyKind::Brute;

	const EnemyKind WAVE_ONE[] = {
		V, V, V, V, V, V, V, V, V, V
	};
	const EnemyKind WAVE_TWO[] = {
		R, V, V, R, V, V, R, V, R, V, V, R, V, R
	};
	const EnemyKind WAVE_THREE[] = {
		B, V, R, B, V, V, R, B, R, R, V, B, V, B, R, V, R, B
	};

	const StageWave WAVES[] = {
		{ WAVE_ONE, sizeof(WAVE_ONE) / sizeof(WAVE_ONE[0]), 1.25f, 3.0f },
		{ WAVE_TWO, sizeof(WAVE_TWO) / sizeof(WAVE_TWO[0]), 1.0f, 4.0f },
		{ WAVE_THREE, sizeof(WAVE_THREE) / sizeof(WAVE_THREE[0]), 0.85f, 4.0f }
	};
}

const StageDefinition BIOS_DISPOSAL_STAGE = {
	{ 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT },
	{ SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f },
	{ 600, 405 },
	100,
	RELAY_POSITIONS, sizeof(RELAY_POSITIONS) / sizeof(RELAY_POSITIONS[0]),
	WAVES, sizeof(WAVES) / sizeof(WAVES[0])
};
