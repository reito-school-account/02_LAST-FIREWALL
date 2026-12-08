#ifndef GAME_PLAY_H_
#define GAME_PLAY_H_

#include "scene.h"

bool GamePlay_Enter(const GameData* data);
SceneId GamePlay_Update(GameData* data, float deltaSeconds);
void GamePlay_Draw(const GameData* data);

#endif
