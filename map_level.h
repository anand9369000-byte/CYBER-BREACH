#ifndef MAP_LEVEL_H
#define MAP_LEVEL_H

#include "game_defs.h"

void Map_LoadLevel(GameContext *ctx, int level);
bool Map_IsWalkable(const GameContext *ctx, int r, int c);
void Map_ToggleWall(GameContext *ctx, int r, int c);

#endif