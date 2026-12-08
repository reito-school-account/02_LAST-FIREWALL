#ifndef CHARACTER_TUNING_H_
#define CHARACTER_TUNING_H_

#include "scene.h"

//キャラ強化画面の更新。次に表示する画面を返す。
SceneId CharacterTuning_Update(GameData* data);
//キャラ強化画面の描画。
void CharacterTuning_Draw(const GameData* data);

#endif
