#include "Stage01.h"

namespace
{
	const GSvector2 NORTH[] = { { 460, 110 }, { 460, 211 }, { 640, 211 } };
	const GSvector2 EAST[] = { { 1220, 253 }, { 927, 253 }, { 927, 365 } };
	const GSvector2 SOUTH[] = { { 820, 605 }, { 820, 501 }, { 640, 501 } };
	const GSvector2 WEST[] = { { 60, 474 }, { 353, 474 }, { 353, 365 } };
	const StageLane LANES[] = {
		{ NORTH, 3, 2 },
		{ EAST, 3, 2 },
		{ SOUTH, 3, 2 },
		{ WEST, 3, 2 }
	};

	constexpr size_t N = 0;
	constexpr size_t E = 1;
	constexpr size_t S = 2;
	constexpr size_t W = 3;
	constexpr EnemyKind V = EnemyKind::Virus;
	constexpr EnemyKind R = EnemyKind::Runner;
	constexpr EnemyKind B = EnemyKind::Brute;

	const StageSpawn WAVE_ONE[] = {
		{ N, V }, { W, V }, { N, V }, { S, V }, { E, V }, { W, V },
		{ S, V }, { E, V }, { N, V }, { W, V }
	};
	const StageSpawn WAVE_TWO[] = {
		{ E, R }, { S, V }, { E, V }, { N, R }, { W, V }, { N, V },
		{ S, R }, { S, V }, { W, R }, { E, V }, { N, V }, { W, R },
		{ S, V }, { E, R }
	};
	const StageSpawn WAVE_THREE[] = {
		{ W, B }, { N, V }, { E, R }, { S, B }, { W, V }, { E, V },
		{ N, R }, { N, B }, { S, R }, { W, R }, { S, V }, { E, B },
		{ N, V }, { W, B }, { E, R }, { S, V }, { N, R }, { S, B }
	};

	const StageWave WAVES[] = {
		{ WAVE_ONE, sizeof(WAVE_ONE) / sizeof(WAVE_ONE[0]), 1.25f, 3.0f },
		{ WAVE_TWO, sizeof(WAVE_TWO) / sizeof(WAVE_TWO[0]), 1.0f, 4.0f },
		{ WAVE_THREE, sizeof(WAVE_THREE) / sizeof(WAVE_THREE[0]), 0.85f, 4.0f }
	};
}

const StageDefinition BIOS_DISPOSAL_STAGE = {
	{ 44, 96, 1236, 620 },
	{ 640, 365 },
	{ 600, 405 },
	100,
	LANES, sizeof(LANES) / sizeof(LANES[0]),
	WAVES, sizeof(WAVES) / sizeof(WAVES[0])
};
