#include <windows.h>                                                       // Include Win32 GUI API (windows, timers, input, painting)
#include <stdlib.h>                                                        // Include rand() and srand() for random numbers
#include <time.h>                                                          // Include time() to seed the random number generator
#include "game_defs.h"                                                     // Include shared constants, enums, and GameContext struct
#include "map_level.h"                                                     // Include Map_LoadLevel and Map_ToggleWall
#include "guard_ai.h"                                                      // Include AI_UpdateGuards
#include "player_hack.h"                                                   // Include Player_Move, Player_TriggerEMP, Player_HandleHackKey
#include "score_io.h"                                                      // Include Score_LoadLeaderboard, Score_SaveNew, Audio_PlayAlert
#include "renderer.h"                                                      // Include Render_GameFrame

static GameContext g_ctx;                                                  // Global struct holding the entire live game state

static void InitGame(void) {                                               // Set up the game when the app first launches
    memset(&g_ctx, 0, sizeof(GameContext));                                // Clear all fields of g_ctx to 0 safely
    g_ctx.showAiPaths = true;                                              // Turn on pink BFS path lines by default
    g_ctx.state = STATE_PLAYING;                                           // Start in normal active playing state
    Score_LoadLeaderboard(&g_ctx);                                         // Load saved top 5 scores from scores.dat
    Map_LoadLevel(&g_ctx, 1);                                              // Load Level 1 maze, player, and guards
}                                                                          // End InitGame

static LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) { // Handles every Windows event (timer, keys, mouse, paint)
    switch (uMsg) {                                                        // Check which type of Windows message arrived
        case WM_CREATE:                                                    // Runs once when the window is first created
            SetTimer(hwnd, 1, 33, NULL);                                   // Start timer #1 firing every 33 ms (~30 FPS)
            return 0;                                                      // Tell Windows we handled WM_CREATE

        case WM_TIMER:                                                     // Runs automatically every ~33 ms (the game loop)
            if ((g_ctx.state == STATE_PLAYING || g_ctx.state == STATE_HACKING) && !g_ctx.editMode) { // Tick during play/hack unless Map Editor is open
                g_ctx.traceTimer--;                                        // Subtract 1 frame from the trace countdown timer
                if (g_ctx.traceTimer <= 0) {                               // Check if the player ran out of time
                    g_ctx.state = STATE_GAMEOVER;                          // Switch state to Game Over
                    Audio_PlayAlert();                                     // Play low alert beep
                    Score_SaveNew(&g_ctx, "HACKER_1");                     // Save final score to leaderboard file
                } else {                                                   // If time is still remaining
                    AI_UpdateGuards(&g_ctx);                               // Update guard BFS paths and move guards (2x if hacking)
                }                                                          // End trace timer check
            }                                                              // End active game check
            InvalidateRect(hwnd, NULL, FALSE);                             // Request a redraw without erasing background (no flicker)
            return 0;                                                      // Tell Windows we handled WM_TIMER

        case WM_LBUTTONDOWN:                                               // Runs when the left mouse button is clicked
            if (g_ctx.editMode) {                                          // Only edit walls if Map Editor ('E') is active
                int mx = LOWORD(lParam) - 24;                              // Get click X pixel relative to maze left offset (24px)
                int my = HIWORD(lParam) - 58;                              // Get click Y pixel relative to maze top offset (58px)
                int c = mx / TILE_SIZE;                                    // Convert pixel X to grid column index
                int r = my / TILE_SIZE;                                    // Convert pixel Y to grid row index
                Map_ToggleWall(&g_ctx, r, c);                              // Add or remove a wall at that grid cell
                InvalidateRect(hwnd, NULL, FALSE);                         // Redraw screen immediately to show the new wall
            }                                                              // End editMode check
            return 0;                                                      // Tell Windows we handled WM_LBUTTONDOWN

        case WM_KEYDOWN:                                                   // Runs whenever a keyboard key is pressed
            if (wParam == 'R') {                                           // If user pressed 'R' (Restart)
                g_ctx.player.score = 0;                                    // Reset player score to 0
                g_ctx.state = STATE_PLAYING;                               // Reset game state to playing
                Map_LoadLevel(&g_ctx, 1);                                  // Reload Level 1 from scratch
            } else if (wParam == 'V') {                                    // Else if user pressed 'V' (Visual BFS toggle)
                g_ctx.showAiPaths = !g_ctx.showAiPaths;                    // Flip showAiPaths on/off
            } else if (wParam == 'E') {                                    // Else if user pressed 'E' (Map Editor toggle)
                g_ctx.editMode = !g_ctx.editMode;                          // Flip editMode on/off
            } else if (g_ctx.state == STATE_HACKING) {                     // Else if currently hacking a terminal
                if (wParam == VK_SPACE) {                                  // If Spacebar was pressed mid-hack
                    Player_TriggerEMP(&g_ctx);                             // Trigger EMP to freeze the 2x-speed guards
                } else if (wParam == 'W' || wParam == 'A' || wParam == 'S' || wParam == 'D') { // If W, A, S, or D was pressed
                    Player_HandleHackKey(&g_ctx, (char)wParam);            // Check key against the 5-letter terminal password
                }                                                          // End hacking key check
            } else if (g_ctx.state == STATE_PLAYING) {                     // Else if in normal walking state
                if (wParam == 'W' || wParam == VK_UP) Player_Move(&g_ctx, -1, 0, 0);    // Move Up on W or Up Arrow
                else if (wParam == 'D' || wParam == VK_RIGHT) Player_Move(&g_ctx, 0, 1, 1); // Move Right on D or Right Arrow
                else if (wParam == 'S' || wParam == VK_DOWN) Player_Move(&g_ctx, 1, 0, 2);  // Move Down on S or Down Arrow
                else if (wParam == 'A' || wParam == VK_LEFT) Player_Move(&g_ctx, 0, -1, 3); // Move Left on A or Left Arrow
                else if (wParam == VK_SPACE) Player_TriggerEMP(&g_ctx);    // Trigger EMP freeze on Spacebar
            }                                                              // End state key routing
            InvalidateRect(hwnd, NULL, FALSE);                             // Redraw screen immediately after key press
            return 0;                                                      // Tell Windows we handled WM_KEYDOWN

        case WM_PAINT: {                                                   // Runs whenever the window needs to be redrawn
            PAINTSTRUCT ps;                                                // Struct holding Windows paint metadata
            HDC hdc = BeginPaint(hwnd, &ps);                               // Start painting and get window device context
            RECT rc;                                                       // Rect to store the window's inner width and height
            GetClientRect(hwnd, &rc);                                      // Read current inner dimensions of the game window
            Render_GameFrame(hdc, rc.right - rc.left, rc.bottom - rc.top, &g_ctx); // Draw full double-buffered frame
            EndPaint(hwnd, &ps);                                           // Finish painting and release device context
            return 0;                                                      // Tell Windows we handled WM_PAINT
        }                                                                  // End WM_PAINT block

        case WM_DESTROY:                                                   // Runs when the user closes the game window
            KillTimer(hwnd, 1);                                            // Stop the 33 ms game loop timer
            PostQuitMessage(0);                                            // Tell Windows to exit the message loop cleanly
            return 0;                                                      // Tell Windows we handled WM_DESTROY
    }                                                                      // End switch (uMsg)
    return DefWindowProcA(hwnd, uMsg, wParam, lParam);                     // Let Windows handle any other default events
}                                                                          // End WindowProc

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) { // Windows GUI entry point (like main())
    (void)hPrevInstance;                                                   // Silence unused parameter warning
    (void)lpCmdLine;                                                       // Silence unused parameter warning
    srand((unsigned int)time(NULL));                                       // Seed rand() with current clock time for random codes
    InitGame();                                                            // Initialize game state, scores, and Level 1

    const char CLASS_NAME[] = "CyberBreachGameClass";                      // Unique internal class name for this window
    WNDCLASSA wc = { 0 };                                                  // Create zero-initialized window class struct
    wc.lpfnWndProc = WindowProc;                                           // Connect our WindowProc function to handle events
    wc.hInstance = hInstance;                                              // Attach this program's instance handle
    wc.lpszClassName = CLASS_NAME;                                         // Assign the window class name
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);                              // Use the standard arrow mouse cursor
    RegisterClassA(&wc);                                                   // Register the window class with Windows

    HWND hwnd = CreateWindowExA(                                           // Create the actual desktop application window
        0, CLASS_NAME, "CYBER-BREACH: Tactical Hacking & BFS AI Heist (C Group Project)", // Window class and title bar text
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1220, 730,      // Standard window frame, default pos, 1220x730 size
        NULL, NULL, hInstance, NULL                                        // No parent window, no menu, app instance, no extra data
    );                                                                     // End CreateWindowExA

    if (!hwnd) return 0;                                                   // Exit immediately if window creation failed
    ShowWindow(hwnd, nCmdShow);                                            // Make the game window visible on screen

    MSG msg = { 0 };                                                       // Struct to hold incoming Windows messages
    while (GetMessageA(&msg, NULL, 0, 0)) {                                // Main loop: wait for next Windows event until quit
        TranslateMessage(&msg);                                            // Convert raw key presses into character messages
        DispatchMessageA(&msg);                                            // Send the message straight to our WindowProc()
    }                                                                      // End message loop
    return 0;                                                              // Return 0 to Windows indicating clean exit
}                                                                          // End WinMain