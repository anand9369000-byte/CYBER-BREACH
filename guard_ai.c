#include "guard_ai.h"                                                      // Include AI function declarations and game structs
#include "map_level.h"                                                     // Include Map_IsWalkable to check for walls
#include "score_io.h"                                                      // Include Audio_PlayAlert and Score_SaveNew
#include <stdlib.h>                                                        // Include standard library utilities
#include <string.h>                                                        // Include memset to initialize arrays quickly

static const int DR[4] = { -1, 0, 1, 0 };                                  // Row changes for 4 directions: Up, Right, Down, Left
static const int DC[4] = { 0, 1, 0, -1 };                                  // Col changes for 4 directions: Up, Right, Down, Left

void AI_ComputeBFS(GameContext *ctx, Guard *g) {                           // Find shortest path from guard g to player using BFS
    bool visited[GRID_ROWS][GRID_COLS] = { false };                        // Track which grid cells BFS has already checked
    int parentR[GRID_ROWS][GRID_COLS];                                     // Store parent row for each cell to rebuild the path
    int parentC[GRID_ROWS][GRID_COLS];                                     // Store parent col for each cell to rebuild the path
    int qR[GRID_ROWS * GRID_COLS];                                         // Queue storing row coordinates to explore next
    int qC[GRID_ROWS * GRID_COLS];                                         // Queue storing col coordinates to explore next
    int head = 0, tail = 0;                                                // Queue front (head) and back (tail) pointers

    memset(parentR, -1, sizeof(parentR));                                  // Fill parent row array with -1 (no parent yet)
    memset(parentC, -1, sizeof(parentC));                                  // Fill parent col array with -1 (no parent yet)

    qR[tail] = g->r;                                                       // Push guard's starting row into the queue
    qC[tail] = g->c;                                                       // Push guard's starting col into the queue
    tail++;                                                                // Move queue tail forward by 1
    visited[g->r][g->c] = true;                                            // Mark guard's starting tile as visited

    int targetR = ctx->player.r;                                           // Save player's current row as the BFS goal
    int targetC = ctx->player.c;                                           // Save player's current col as the BFS goal
    bool found = false;                                                    // Flag to track whether a path to player exists

    while (head < tail) {                                                  // Keep searching while the queue is not empty
        int cr = qR[head];                                                 // Pop current row from the front of the queue
        int cc = qC[head];                                                 // Pop current col from the front of the queue
        head++;                                                            // Move queue head forward by 1

        if (cr == targetR && cc == targetC) {                              // Check if we reached the player's position
            found = true;                                                  // Mark that the shortest path was found
            break;                                                         // Stop BFS early since we reached the goal
        }                                                                  // End target check

        for (int d = 0; d < 4; d++) {                                      // Check all 4 neighbor tiles (Up, Right, Down, Left)
            int nr = cr + DR[d];                                           // Calculate neighbor's row coordinate
            int nc = cc + DC[d];                                           // Calculate neighbor's col coordinate
            if (Map_IsWalkable(ctx, nr, nc) && !visited[nr][nc]) {         // If neighbor is open (not wall) and unvisited
                visited[nr][nc] = true;                                    // Mark neighbor as visited
                parentR[nr][nc] = cr;                                      // Record current row as neighbor's parent
                parentC[nr][nc] = cc;                                      // Record current col as neighbor's parent
                qR[tail] = nr;                                             // Push neighbor row to the back of the queue
                qC[tail] = nc;                                             // Push neighbor col to the back of the queue
                tail++;                                                    // Move queue tail forward by 1
            }                                                              // End walkable/unvisited check
        }                                                                  // End 4-direction neighbor loop
    }                                                                      // End BFS while loop

    g->pathLen = 0;                                                        // Reset guard's saved path length to 0
    if (!found) return;                                                    // Exit if walls completely block the player

    int tempR[GRID_ROWS * GRID_COLS];                                      // Temporary array to hold reversed path rows
    int tempC[GRID_ROWS * GRID_COLS];                                      // Temporary array to hold reversed path cols
    int count = 0;                                                         // Number of steps traced back from player to guard
    int currR = targetR, currC = targetC;                                  // Start backtracking from the player's tile

    while (!(currR == g->r && currC == g->c) && count < GRID_ROWS * GRID_COLS) { // Loop back until reaching the guard
        tempR[count] = currR;                                              // Save current step row in temp array
        tempC[count] = currC;                                              // Save current step col in temp array
        count++;                                                           // Increase step counter by 1
        int pr = parentR[currR][currC];                                    // Look up the parent row we came from
        int pc = parentC[currR][currC];                                    // Look up the parent col we came from
        currR = pr;                                                        // Move backtracking row one step toward guard
        currC = pc;                                                        // Move backtracking col one step toward guard
    }                                                                      // End backtracking loop

    for (int i = 0; i < count; i++) {                                      // Reverse temp path so it goes guard -> player
        g->pathR[i] = tempR[count - 1 - i];                                // Copy row in forward order into guard's pathR
        g->pathC[i] = tempC[count - 1 - i];                                // Copy col in forward order into guard's pathC
    }                                                                      // End reverse copy loop
    g->pathLen = count;                                                    // Store final shortest path length on the guard
}                                                                          // End AI_ComputeBFS

void AI_UpdateGuards(GameContext *ctx) {                                   // Update all guards once every game timer tick
    if (ctx->player.empFreezeTimer > 0) {                                  // Check if player's EMP freeze is still active
        ctx->player.empFreezeTimer--;                                      // Count down freeze timer by 1 frame
        return;                                                            // Skip moving guards while they are frozen
    }                                                                      // End EMP freeze check

    for (int i = 0; i < ctx->numGuards; i++) {                             // Loop through every active guard in the level
        Guard *g = &ctx->guards[i];                                        // Get a pointer to the current guard
        AI_ComputeBFS(ctx, g);                                             // Recompute shortest path to the player
        g->alerting = (g->pathLen > 0 && g->pathLen <= 8);                 // Alert if player is within 8 steps along path

        if (g->moveCooldown > 0) {                                         // Check if guard must still wait before stepping
            g->moveCooldown--;                                             // Reduce wait timer by 1 frame
            continue;                                                      // Skip movement for this guard on this frame
        }                                                                  // End cooldown check

        int baseCooldown = g->alerting ? 5 : 8;                            // Faster when alerting (5 frames) vs normal (8)
        if (ctx->state == STATE_HACKING) {                                 // Check if player is currently hacking a terminal
            baseCooldown = baseCooldown / 2;                               // Cut wait time in half (2x overdrive speed)
            if (baseCooldown < 2) baseCooldown = 2;                        // Clamp minimum cooldown to 2 frames so it's playable
        }                                                                  // End hacking overdrive check
        g->moveCooldown = baseCooldown;                                    // Reset guard's cooldown timer for its next step

        if (g->pathLen > 0) {                                              // Make sure a valid next step exists
            int nextR = g->pathR[0];                                       // Read the very next row on the BFS shortest path
            int nextC = g->pathC[0];                                       // Read the very next col on the BFS shortest path
            if (nextR < g->r) g->dir = 0;                                  // Facing Up if moving to a smaller row
            else if (nextC > g->c) g->dir = 1;                             // Facing Right if moving to a larger col
            else if (nextR > g->r) g->dir = 2;                             // Facing Down if moving to a larger row
            else if (nextC < g->c) g->dir = 3;                             // Facing Left if moving to a smaller col

            g->r = nextR;                                                  // Move guard to the next row
            g->c = nextC;                                                  // Move guard to the next col
        }                                                                  // End guard step movement

        if (g->r == ctx->player.r && g->c == ctx->player.c) {              // Check if guard landed on the player's tile
            ctx->state = STATE_GAMEOVER;                                   // Switch game state to Game Over
            Audio_PlayAlert();                                             // Play low alert beep in the background
            Score_SaveNew(ctx, "HACKER_1");                                // Save player's final score to leaderboard file
            return;                                                        // Stop updating remaining guards immediately
        }                                                                  // End capture check
    }                                                                      // End guard loop
}                                                                          // End AI_UpdateGuards