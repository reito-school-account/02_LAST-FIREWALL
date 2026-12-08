#ifndef GAME_OVER_H_
#define GAME_OVER_H_

#include "scene.h"

//ゲームオーバー画面の更新。次に表示する画面を返す。
SceneId GameOver_Update(GameData* data);
//ゲームオーバー画面の描画。
void GameOver_Draw(const GameData* data);

#endif
