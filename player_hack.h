#ifndef PLAYER_HACK_H
#define PLAYER_HACK_H

#include "game_defs.h"

void Player_Move(GameContext *ctx, int dr, int dc, int dir);
void Player_TriggerEMP(GameContext *ctx);
void Player_HandleHackKey(GameContext *ctx, char key);

#endif