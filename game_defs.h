#ifndef GAME_DEFS_H                                                        // Include guard: if GAME_DEFS_H is not defined yet...
#define GAME_DEFS_H                                                        // ...define it so this file isn't included twice in one build

#include <windows.h>                                                       // Include Win32 types and API definitions
#include <stdbool.h>                                                       // Include bool, true, and false data types in C

#define GRID_ROWS 17                                                       // Total number of rows in the maze grid
#define GRID_COLS 25                                                       // Total number of columns in the maze grid
#define TILE_SIZE 36                                                       // Width and height of each grid tile in pixels
#define MAX_GUARDS 4                                                       // Maximum number of AI guards allowed per level
#define MAX_TERMINALS 4                                                    // Maximum number of hackable terminals per level
#define MAX_SCORES 5                                                       // Number of top high scores saved on the leaderboard

typedef enum {                                                             // Define named integer constants for every grid cell type
    TILE_EMPTY = 0,                                                        // 0 = Open floor tile (walkable)
    TILE_WALL = 1,                                                         // 1 = Solid wall tile (blocks movement & BFS)
    TILE_DATA_NODE = 2,                                                    // 2 = Collectible cyan data dot (+10 points)
    TILE_TERMINAL = 3,                                                     // 3 = Yellow terminal ('T') that starts hacking
    TILE_EXIT = 4                                                          // 4 = Exit tile ('EX') to finish the level
} TileType;                                                                // Name of this enum type

typedef enum {                                                             // Define named integer constants for game screen states
    STATE_PLAYING = 0,                                                     // 0 = Normal movement & sneaking state
    STATE_HACKING,                                                         // 1 = Active terminal breach (guards move 2x speed)
    STATE_GAMEOVER,                                                        // 2 = Player caught by guard or ran out of time
    STATE_VICTORY                                                          // 3 = All levels cleared successfully
} GameState;                                                               // Name of this enum type

typedef struct {                                                           // Structure holding all data for the player
    int r, c;                                                              // Current row (r) and column (c) on the grid
    int dir; // 0:Up, 1:Right, 2:Down, 3:Left                              // Direction the player is currently facing
    int score;                                                             // Player's current accumulated score
    int empCharges;                                                        // Number of EMP freezes remaining
    int empFreezeTimer;                                                    // Countdown frames left while guards are frozen
    int terminalsHacked;                                                   // How many terminals the player has hacked this level
    int totalTerminals;                                                    // Total terminals required to unlock the exit
} Player;                                                                  // Name of the player struct type

typedef struct {                                                           // Structure holding all data for one AI guard
    int r, c;                                                              // Guard's current row (r) and column (c) on the grid
    int dir;                                                               // Direction the guard is facing (0..3)
    int moveCooldown;                                                      // Frames to wait before taking the next step
    bool alerting;                                                         // True when player is close (<= 8 steps away)
    int pathR[GRID_ROWS * GRID_COLS];                                      // Array of row coordinates for guard's BFS shortest path
    int pathC[GRID_ROWS * GRID_COLS];                                      // Array of col coordinates for guard's BFS shortest path
    int pathLen;                                                           // Number of steps currently stored in pathR/pathC
} Guard;                                                                   // Name of the guard struct type

typedef struct {                                                           // Structure holding one saved leaderboard entry
    char name[16];                                                         // Player name string (up to 15 chars + '\0')
    int score;                                                             // Final score achieved in that run
    int level;                                                             // Level reached in that run
} ScoreEntry;                                                              // Name of the score entry struct type

typedef struct {                                                           // Master struct bundling the entire live game state
    int grid[GRID_ROWS][GRID_COLS];                                        // 2D array storing TileType for every cell in the maze
    Player player;                                                         // The single player object
    Guard guards[MAX_GUARDS];                                              // Array holding up to 4 AI guard objects
    int numGuards;                                                         // Actual number of active guards in the current level
    int currentLevel;                                                      // Current level number (1 or 2)
    int traceTimer;                                                        // Remaining time in frames (~30 frames = 1 second)
    bool showAiPaths;                                                      // True when pink BFS path lines ('V') are visible
    bool editMode;                                                         // True when live Map Wall Editor ('E') is active
    GameState state;                                                       // Current state (playing, hacking, gameover, victory)
    char hackCode[6];                                                      // Random 5-char WASD hack password + '\0' terminator
    int hackProgress;                                                      // How many password letters typed correctly so far (0..5)
    ScoreEntry leaderboard[MAX_SCORES];                                    // Array holding the top 5 sorted high scores
} GameContext;                                                             // Name of the master game context struct type

#endif                                                                     // End of GAME_DEFS_H include guard