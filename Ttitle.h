#ifndef TTITLE_H_
#define TTITLE_H_

#include "scene.h"

//タイトル画面の更新。次に表示する画面を返す。
SceneId Title_Update(GameData* data);
//タイトル画面の描画。
void Title_Draw(const GameData* data);

#endif
