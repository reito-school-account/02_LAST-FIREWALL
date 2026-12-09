#include "StageDefinition.h"

#include "Log.h"
#include "scene.h"
#include "ui.h"
#include <stdio.h>
#include <string.h>
#include <string>

namespace
{
	struct StageEntry
	{
		const char* name;
		const char* wavePath;
		int coreHp;
	};

	// ステージ管理。
	const StageEntry STAGES[] = {
		{ "BIOS GATE", "assets/stages/stage01.csv", 100 },
		{ "カーネルウェイ", "assets/stages/stage02.csv", 110 },
		{ "OSロビー", "assets/stages/stage03.csv", 120 },
		{ "ルーター基地局", "assets/stages/stage04.csv", 130 },
		{ "サーバーセンター", "assets/stages/stage05.csv", 140 },
		{ "最後の壁", "assets/stages/stage06.csv", 150 }
	};
	static_assert(sizeof(STAGES) / sizeof(STAGES[0]) == STAGE_COUNT, "Stage count mismatch");

	// false を返すと、このステージは読み込み失敗　開発中になる
	bool AddEnemy(StageWave& wave, char symbol, const char* path, int lineNumber)
	{
		switch (symbol)
		{
		case 'V':
			wave.spawns.push_back(EnemyKind::Virus);
			return true;
		case 'R':
			wave.spawns.push_back(EnemyKind::Runner);
			return true;
		case 'B':
			wave.spawns.push_back(EnemyKind::Brute);
			return true;
		default:
			// 打ち間違いに気づけるように失敗にする。全角文字は表示できないので ? にする。
			Log_Error("Stage: %s line %d has an unknown enemy '%c'. Use half-width V, R or B.",
				path, lineNumber, static_cast<unsigned char>(symbol) < 128 ? symbol : '?');
			return false;
		}
	}

	bool ReadLine(FILE* file, std::string& line)
	{
		line.clear();
		char buffer[256];
		while (fgets(buffer, sizeof(buffer), file) != nullptr)
		{
			line.append(buffer);
			if (!line.empty() && line.back() == '\n') break;
		}
		return !line.empty();
	}

	// 1行が1ウェーブ: 準備秒,出現間隔,敵の並び
	bool ReadWaves(FILE* file, const char* path, std::vector<StageWave>& waves)
	{
		std::string line;
		for (int lineNumber = 1; ReadLine(file, line); ++lineNumber)
		{
			// Excelの「CSV UTF-8」で保存すると、先頭に目印(BOM)が付くので飛ばす。
			const char* text = line.c_str();
			if (strncmp(text, "\xEF\xBB\xBF", 3) == 0) text += 3;

			// コメント行と空行（Excelが残す ",,," も含む）は読まない。
			if (strchr("#,\r\n", text[0]) != nullptr) continue;

			StageWave wave = {};
			int symbolsOffset = 0;
			if (sscanf_s(text, "%f,%f, %n", &wave.preparationSeconds, &wave.spawnInterval,
				&symbolsOffset) != 2 || symbolsOffset <= 0 ||
				wave.preparationSeconds < 0.0f || wave.spawnInterval <= 0.0f)
			{
				Log_Error("Stage: %s line %d is not 'seconds,interval,enemies'.", path, lineNumber);
				return false;
			}

			const char* symbols = text + symbolsOffset;
			const size_t symbolLength = strcspn(symbols, ", \t\r\n");
			if (symbolLength == 0)
			{
				Log_Error("Stage: %s line %d is not 'seconds,interval,enemies'.", path, lineNumber);
				return false;
			}

			for (size_t i = 0; i < symbolLength; ++i)
			{
				if (!AddEnemy(wave, symbols[i], path, lineNumber)) return false;
			}
			waves.push_back(wave);
		}

		if (waves.empty())
		{
			Log_Error("Stage: %s has no waves.", path);
			return false;
		}
		return true;
	}
}

//	ステージの名前を返す。範囲外は空文字。
const char* Stage_GetName(int stageIndex)
{
	if (stageIndex < 0 || stageIndex >= STAGE_COUNT) return "";
	return STAGES[stageIndex].name;
}

//	ステージの説明を返す。範囲外は空文字。
bool Stage_IsAvailable(int stageIndex)
{
	return stageIndex >= 0 && stageIndex < STAGE_COUNT && STAGES[stageIndex].wavePath != nullptr;
}

//	ステージの定義を読み込む。失敗したら nullptr を返す。
const StageDefinition* Stage_Load(int stageIndex)
{
	// 同時に遊ぶステージは1つなので、読み込み先も1つでよい。
	static StageDefinition loadedStage;
	if (!Stage_IsAvailable(stageIndex)) return nullptr;
	const StageEntry& entry = STAGES[stageIndex];

	FILE* file = nullptr;
	if (fopen_s(&file, entry.wavePath, "r") != 0 || file == nullptr)
	{
		Log_Error("Stage: could not open %s.", entry.wavePath);
		return nullptr;
	}

	std::vector<StageWave> waves;
	const bool succeeded = ReadWaves(file, entry.wavePath, waves);
	fclose(file);
	if (!succeeded) return nullptr;

	loadedStage.arena = { 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT };
	loadedStage.core = { SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f };
	loadedStage.playerSpawn = { 600, 405 };
	loadedStage.coreHp = entry.coreHp;
	loadedStage.waves = waves;
	return &loadedStage;
}
