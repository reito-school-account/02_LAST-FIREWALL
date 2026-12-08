#include "StageDefinition.h"

#include "Stage01.h"
#include "scene.h"

namespace
{
	struct StageEntry
	{
		const char* name;
		const StageDefinition* definition;
	};

	const StageEntry STAGES[] = {
		{ "BIOS廃棄区画", &BIOS_DISPOSAL_STAGE },
		{ "メモリ迷宮", nullptr },
		{ "ルーター回廊", nullptr },
		{ "冷却炉ネットワーク", nullptr },
		{ "クラウド要塞", nullptr },
		{ "コア侵食領域", nullptr }
	};
	static_assert(sizeof(STAGES) / sizeof(STAGES[0]) == STAGE_COUNT, "Stage count mismatch");
}

const char* Stage_GetName(int stageIndex)
{
	if (stageIndex < 0 || stageIndex >= STAGE_COUNT) return "";
	return STAGES[stageIndex].name;
}

const StageDefinition* Stage_GetDefinition(int stageIndex)
{
	if (stageIndex < 0 || stageIndex >= STAGE_COUNT) return nullptr;
	return STAGES[stageIndex].definition;
}
