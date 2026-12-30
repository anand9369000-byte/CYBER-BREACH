#ifndef GUARD_AI_H
#define GUARD_AI_H

#include "game_defs.h"

void AI_ComputeBFS(GameContext *ctx, Guard *g);
void AI_UpdateGuards(GameContext *ctx);

#endif