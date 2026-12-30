#ifndef SCORE_IO_H
#define SCORE_IO_H

#include "game_defs.h"

void Score_LoadLeaderboard(GameContext *ctx);
void Score_SaveNew(GameContext *ctx, const char *name);
void Audio_PlayPickup(void);
void Audio_PlayHackSuccess(void);
void Audio_PlayAlert(void);

#endif