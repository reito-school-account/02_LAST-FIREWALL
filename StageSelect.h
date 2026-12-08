#ifndef STAGE_SELECT_H_
#define STAGE_SELECT_H_

#include "scene.h"

//ステージマップ画面の更新。次に表示する画面を返す。
SceneId StageSelect_Update(GameData* data);
//ステージマップ画面の描画。
void StageSelect_Draw(const GameData* data);

#endif
