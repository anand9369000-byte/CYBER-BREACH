#include "map_level.h"                                                     // Include map function declarations and game structs
#include <string.h>                                                        // Include memset to reset guard structs to zero

static const char *LEVEL_1[GRID_ROWS] = {                                  // Level 1 maze layout (17 rows x 25 columns of ASCII chars)
    "#########################",                                           // Row 0:  Top outer border wall
    "#P..#.......T.......#...#",                                           // Row 1:  Player start (P), dots (.), terminal (T)
    "#.#.#.#####.###.###.#.#.#",                                           // Row 2:  Interior wall layout
    "#.#...#...#.....#...#.#.#",                                           // Row 3:  Interior wall layout
    "#.#####.#.#######.###.#.#",                                           // Row 4:  Interior wall layout
    "#.......#....G....#.....#",                                           // Row 5:  Guard spawn (G) in upper middle corridor
    "#.###.#######.#####.###.#",                                           // Row 6:  Interior wall layout
    "#...#.......#.......#...#",                                           // Row 7:  Interior wall layout
    "###.#######.#.#######.###",                                           // Row 8:  Interior wall layout
    "#...#.......#.......#...#",                                           // Row 9:  Interior wall layout
    "#.###.#####.#######.###.#",                                           // Row 10: Interior wall layout
    "#.....#....G....#.......#",                                           // Row 11: Second guard spawn (G) in lower middle corridor
    "#.#.###.#######.#.#####.#",                                           // Row 12: Interior wall layout
    "#.#...#.....#...#...#...#",                                           // Row 13: Interior wall layout
    "#.#.#.###.###.#####.#.#E#",                                           // Row 14: Exit tile (E) on the far right
    "#...#.......T.......#...#",                                           // Row 15: Second terminal (T) near the bottom
    "#########################"                                            // Row 16: Bottom outer border wall
};                                                                         // End LEVEL_1 array

static const char *LEVEL_2[GRID_ROWS] = {                                  // Level 2 maze layout (harder: 3 terminals, 4 guards)
    "#########################",                                           // Row 0:  Top outer border wall
    "#P......#...T...#......G#",                                           // Row 1:  Player start (P), terminal (T), guard (G)
    "#.#####.#.#####.#.#####.#",                                           // Row 2:  Interior wall layout
    "#.#...#.....#.....#...#.#",                                           // Row 3:  Interior wall layout
    "#.#.#.#####.#.#####.#.#.#",                                           // Row 4:  Interior wall layout
    "#...#.......#.......#...#",                                           // Row 5:  Interior wall layout
    "###.#######.#.#######.###",                                           // Row 6:  Interior wall layout
    "#....G......T......G....#",                                           // Row 7:  Two guards (G) flanking a central terminal (T)
    "#.#####.######### .####.#",                                           // Row 8:  Interior walls (with one open space gap)
    "#.......#.......#.......#",                                           // Row 9:  Interior wall layout
    "#.#####.#.#####.#.#####.#",                                           // Row 10: Interior wall layout
    "#.#...#...#...#...#...#.#",                                           // Row 11: Interior wall layout
    "#.#.#.#####.#.#####.#.#.#",                                           // Row 12: Interior wall layout
    "#...#.......T.......#...#",                                           // Row 13: Third terminal (T) near the bottom
    "#.#########.#.#########.#",                                           // Row 14: Interior wall layout
    "#..........G#..........E#",                                           // Row 15: Fourth guard (G) and exit (E)
    "#########################"                                            // Row 16: Bottom outer border wall
};                                                                         // End LEVEL_2 array

void Map_LoadLevel(GameContext *ctx, int level) {                          // Parse ASCII level map into ctx->grid and reset level state
    ctx->currentLevel = level;                                             // Store the current level number
    ctx->numGuards = 0;                                                    // Reset active guard count before spawning
    ctx->player.terminalsHacked = 0;                                       // Reset hacked terminal count to 0
    ctx->player.totalTerminals = 0;                                        // Reset total terminal count (counted during parsing)
    ctx->player.empCharges = 2;                                            // Give player 2 fresh EMP charges for the level
    ctx->player.empFreezeTimer = 0;                                        // Make sure guards are not frozen at level start
    ctx->traceTimer = 900; // 30 seconds at 30 FPS                         // Reset countdown timer to 900 frames (~30 seconds)

    const char **layout = (level % 2 == 1) ? LEVEL_1 : LEVEL_2;            // Odd levels use LEVEL_1, even levels use LEVEL_2

    for (int r = 0; r < GRID_ROWS; r++) {                                  // Loop through every row (0 to 16)
        for (int c = 0; c < GRID_COLS; c++) {                              // Loop through every column (0 to 24)
            char ch = layout[r][c];                                        // Read the ASCII character at row r, col c
            ctx->grid[r][c] = TILE_EMPTY;                                  // Default this cell to empty floor first

            if (ch == '#') {                                               // If character is '#'
                ctx->grid[r][c] = TILE_WALL;                               // Mark grid cell as a solid wall
            } else if (ch == '.') {                                        // Else if character is '.'
                ctx->grid[r][c] = TILE_DATA_NODE;                          // Mark grid cell as a collectible blue data dot
            } else if (ch == 'T') {                                        // Else if character is 'T'
                ctx->grid[r][c] = TILE_TERMINAL;                           // Mark grid cell as a hackable yellow terminal
                ctx->player.totalTerminals++;                              // Increase total terminals required to unlock exit
            } else if (ch == 'E') {                                        // Else if character is 'E'
                ctx->grid[r][c] = TILE_EXIT;                               // Mark grid cell as the level exit ('EX')
            } else if (ch == 'P') {                                        // Else if character is 'P'
                ctx->player.r = r;                                         // Set player's starting row
                ctx->player.c = c;                                         // Set player's starting col
                ctx->player.dir = 1;                                       // Face player to the right (direction 1)
            } else if (ch == 'G' && ctx->numGuards < MAX_GUARDS) {         // Else if 'G' and under max guard limit
                Guard *g = &ctx->guards[ctx->numGuards++];                 // Grab next guard slot and increment guard count
                memset(g, 0, sizeof(Guard));                               // Clear all fields of this guard struct to 0
                g->r = r;                                                  // Set guard's starting row
                g->c = c;                                                  // Set guard's starting col
                g->dir = 3;                                                // Face guard to the left (direction 3)
                g->moveCooldown = 6;                                       // Set initial wait timer before guard's first step
            }                                                              // End character type if-else chain
        }                                                                  // End column loop
    }                                                                      // End row loop
}                                                                          // End Map_LoadLevel

bool Map_IsWalkable(const GameContext *ctx, int r, int c) {                // Return true if (r, c) is inside map and not a wall
    if (r < 0 || r >= GRID_ROWS || c < 0 || c >= GRID_COLS) return false;  // Reject out-of-bounds coordinates
    return ctx->grid[r][c] != TILE_WALL;                                   // Walkable as long as the cell is not a wall
}                                                                          // End Map_IsWalkable

void Map_ToggleWall(GameContext *ctx, int r, int c) {                      // Add or remove a wall at (r, c) in Map Editor mode
    if (r <= 0 || r >= GRID_ROWS - 1 || c <= 0 || c >= GRID_COLS - 1) return; // Protect the outer border walls from deletion
    if (r == ctx->player.r && c == ctx->player.c) return;                  // Don't let the user place a wall on top of the player
    if (ctx->grid[r][c] == TILE_WALL) ctx->grid[r][c] = TILE_EMPTY;        // If it's currently a wall, remove it (make empty)
    else if (ctx->grid[r][c] == TILE_EMPTY || ctx->grid[r][c] == TILE_DATA_NODE) // Else if it's empty or a data dot
        ctx->grid[r][c] = TILE_WALL;                                       // Turn it into a solid wall
}                                                                          // End Map_ToggleWall