#ifndef LOBBY_H_
#define LOBBY_H_

#include "scene.h"

//ロビー画面の更新。次に表示する画面を返す。
SceneId Lobby_Update(GameData* data);
//ロビー画面の描画。
void Lobby_Draw(const GameData* data);

#endif
