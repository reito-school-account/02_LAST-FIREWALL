#ifndef SCENE_H_
#define SCENE_H_

#define STAGE_COUNT 6
enum UpgradeId
{
	UPGRADE_HP,
	UPGRADE_SPEED,
	UPGRADE_ATTACK,
	UPGRADE_COUNT
};

typedef enum SceneId
{
  SCENE_TITLE,
	SCENE_LOBBY,
	SCENE_STAGE_SELECT,
	SCENE_CHARACTER_TUNING,
	SCENE_GAME_PLAY,
	SCENE_GAME_CLEAR,
	SCENE_GAME_OVER,
	SCENE_QUIT
}
SceneId;

typedef struct GameData
{
 SceneId scene;
	int coin;
	int selectedStage;
	bool endlessMode;
	int stageCleared[STAGE_COUNT];
	int upgradeLevel[UPGRADE_COUNT];
	int endlessBestScore;
	int endlessBestWave;
	int lastEndlessScore;
	int lastEndlessWave;
	int lastEndlessKills;
	float lastEndlessSeconds;
	bool endlessNewRecord;
}
GameData;

void Scene_Initialize(GameData* data);
void Scene_SaveEndlessRecord(const GameData* data);
void Scene_Update(GameData* data, float deltaSeconds);
void Scene_Draw(const GameData* data, int width, int height);

#endif
