#include "player_hack.h"                                                   // Include player function declarations and game structs
#include "map_level.h"                                                     // Include Map_IsWalkable and Map_LoadLevel
#include "score_io.h"                                                      // Include audio functions and Score_SaveNew
#include <stdlib.h>                                                        // Include rand() for generating random hack codes

static void GenerateHackSequence(GameContext *ctx) {                       // Private helper to create a random 5-key hack code
    const char keys[4] = { 'W', 'A', 'S', 'D' };                           // Allowed keys for the terminal password
    for (int i = 0; i < 5; i++) {                                          // Loop 5 times to fill all 5 password slots
        ctx->hackCode[i] = keys[rand() % 4];                               // Pick a random index (0 to 3) and assign its key
    }                                                                      // End for loop
    ctx->hackCode[5] = '\0';                                               // Add null terminator so hackCode is a valid C string
    ctx->hackProgress = 0;                                                 // Reset player's typed progress back to 0
}                                                                          // End GenerateHackSequence

void Player_Move(GameContext *ctx, int dr, int dc, int dir) {              // Move player by (dr, dc) rows/cols and face dir
    if (ctx->state != STATE_PLAYING) return;                               // Ignore movement unless actively playing
    ctx->player.dir = dir;                                                 // Update the direction the player is facing

    int nr = ctx->player.r + dr;                                           // Calculate target next row coordinate
    int nc = ctx->player.c + dc;                                           // Calculate target next col coordinate
    if (!Map_IsWalkable(ctx, nr, nc)) return;                              // Stop if target tile is a wall or out of bounds

    ctx->player.r = nr;                                                    // Commit player's new row position
    ctx->player.c = nc;                                                    // Commit player's new col position

    int tile = ctx->grid[nr][nc];                                          // Read what kind of tile the player stepped onto
    if (tile == TILE_DATA_NODE) {                                          // If player stepped on a blue data dot
        ctx->grid[nr][nc] = TILE_EMPTY;                                    // Remove the dot from the grid
        ctx->player.score += 10;                                           // Award +10 points
        Audio_PlayPickup();                                                // Play high short pickup beep
    } else if (tile == TILE_TERMINAL) {                                    // Else if player stepped on a yellow 'T' terminal
        ctx->state = STATE_HACKING;                                        // Switch game state to hacking (guards speed up 2x)
        GenerateHackSequence(ctx);                                         // Generate a new random 5-key WASD password
        Audio_PlayAlert();                                                 // Play alert beep to signal breach started
    } else if (tile == TILE_EXIT) {                                        // Else if player stepped on the 'EX' exit tile
        if (ctx->player.terminalsHacked >= ctx->player.totalTerminals) {   // Check if all terminals in the level are hacked
            ctx->player.score += ctx->traceTimer;                          // Add remaining trace timer frames as bonus points
            Audio_PlayHackSuccess();                                       // Play success beep
            if (ctx->currentLevel < 2) {                                   // If player is still on Level 1
                Map_LoadLevel(ctx, ctx->currentLevel + 1);                 // Load Level 2
            } else {                                                       // Otherwise player just finished the final level
                ctx->state = STATE_VICTORY;                                // Switch game state to Victory
                Score_SaveNew(ctx, "HACKER_1");                            // Save final score to the binary leaderboard
            }                                                              // End level check
        }                                                                  // End unlocked exit check
    }                                                                      // End tile type if-else chain
}                                                                          // End Player_Move

void Player_TriggerEMP(GameContext *ctx) {                                 // Freeze all guards when SPACE is pressed
    if ((ctx->state != STATE_PLAYING && ctx->state != STATE_HACKING) || ctx->player.empCharges <= 0) return; // Allow only during play/hack if charges > 0
    ctx->player.empCharges--;                                              // Spend 1 EMP charge
    ctx->player.empFreezeTimer = 90;                                       // Freeze guards for 90 frames (~3 seconds at 30 FPS)
    Audio_PlayHackSuccess();                                               // Play EMP activation beep
}                                                                          // End Player_TriggerEMP

void Player_HandleHackKey(GameContext *ctx, char key) {                    // Check a W/A/S/D key typed during terminal hacking
    if (ctx->state != STATE_HACKING) return;                               // Ignore if not currently hacking a terminal
    if (key == ctx->hackCode[ctx->hackProgress]) {                         // Check if pressed key matches the next required letter
        ctx->hackProgress++;                                               // Advance progress to the next letter
        Audio_PlayPickup();                                                // Play positive beep for correct key
        if (ctx->hackProgress >= 5) {                                      // Check if all 5 letters were typed correctly
            ctx->grid[ctx->player.r][ctx->player.c] = TILE_EMPTY;          // Clear the hacked terminal from the grid
            ctx->player.terminalsHacked++;                                 // Increase hacked terminal count by 1
            ctx->player.score += 250;                                      // Award +250 points for hacking the terminal
            ctx->state = STATE_PLAYING;                                    // Return to normal playing state (normal guard speed)
            Audio_PlayHackSuccess();                                       // Play hack complete beep
        }                                                                  // End hack completion check
    } else {                                                               // If player pressed the wrong key
        ctx->hackProgress = 0;                                             // Reset code progress back to the beginning
        ctx->traceTimer -= 45;                                             // Subtract 45 frames (~1.5 seconds) as a penalty
        Audio_PlayAlert();                                                 // Play low error beep
    }                                                                      // End correct/wrong key check
}                                                                          // End Player_HandleHackKey