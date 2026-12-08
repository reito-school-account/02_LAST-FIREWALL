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
		{ "BIOS GATE", &BIOS_DISPOSAL_STAGE },
		{ "カーネルウェイ", nullptr },
		{ "OSロビー", nullptr },
		{ "ルーター基地局", nullptr },
		{ "サーバーセンター", nullptr },
		{ "最後の壁", nullptr }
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
