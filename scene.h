#ifndef SCENE_H_
#define SCENE_H_

#define STAGE_COUNT 6
#define UPGRADE_COUNT 3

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
	int stageCleared[STAGE_COUNT];
	int upgradeLevel[UPGRADE_COUNT];
}
GameData;

void Scene_Initialize(GameData* data);
void Scene_Update(GameData* data);
void Scene_Draw(const GameData* data);

#endif
