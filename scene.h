#ifndef SCENE_H_
#define SCENE_H_

#define STAGE_COUNT 6      //ステージ（区画）の数
#define UPGRADE_COUNT 3    //恒久強化の種類の数

//画面の種類
typedef enum SceneId
{
	SCENE_TITLE,            //タイトル
	SCENE_LOBBY,            //ロビー
	SCENE_STAGE_SELECT,     //ステージマップ
	SCENE_CHARACTER_TUNING, //キャラ強化
	SCENE_GAME_PLAY,        //本編
	SCENE_GAME_CLEAR,       //クリア
	SCENE_GAME_OVER,        //ゲームオーバー
	SCENE_QUIT              //ゲームを終了する
}
SceneId;

//画面をまたいで使うデータ
typedef struct GameData
{
	SceneId scene;                   //今の画面
	int coin;                        //所持コイン
	int selectedStage;               //出撃するステージ（0から数える）
	int stageCleared[STAGE_COUNT];   //クリアしたステージは1
	int upgradeLevel[UPGRADE_COUNT]; //恒久強化の段階
}
GameData;

//画面の管理（scene.cpp）
void Scene_Initialize(GameData* data);
void Scene_Update(GameData* data);
void Scene_Draw(const GameData* data);

#endif
