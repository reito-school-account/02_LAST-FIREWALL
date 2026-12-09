#ifndef STAGE_SELECT_H_
#define STAGE_SELECT_H_

#include "scene.h"

SceneId StageSelect_Update(GameData* data, float deltaSeconds);
void StageSelect_Draw(const GameData* data, int width, int height);

#endif
