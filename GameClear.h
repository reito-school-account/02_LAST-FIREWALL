#ifndef GAME_CLEAR_H_
#define GAME_CLEAR_H_

#include "scene.h"

//クリア画面の更新。次に表示する画面を返す。
SceneId GameClear_Update(GameData* data);
//クリア画面の描画。
void GameClear_Draw(const GameData* data);

#endif
