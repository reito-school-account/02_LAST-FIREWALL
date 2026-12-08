#ifndef GAME_PLAY_H_
#define GAME_PLAY_H_

#include "scene.h"

//本編の画面の更新。次に表示する画面を返す。
SceneId GamePlay_Update(GameData* data);
//本編の画面の描画。
void GamePlay_Draw(const GameData* data);

#endif
