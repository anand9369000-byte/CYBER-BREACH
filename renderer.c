#include "renderer.h"                                                      // Include Render_GameFrame declaration & structs
#include <stdio.h>                                                         // Include sprintf for formatting HUD/score text
#include <string.h>                                                        // Include strlen for TextOutA lengths

void Render_GameFrame(HDC hdc, int width, int height, const GameContext *ctx) { // Draw 1 full frame onto the window
    HDC memDC = CreateCompatibleDC(hdc);                                   // Create hidden memory canvas (double buffer)
    HBITMAP memBmp = CreateCompatibleBitmap(hdc, width, height);           // Create blank image matching window size
    HBITMAP oldBmp = (HBITMAP)SelectObject(memDC, memBmp);                 // Attach blank image to hidden canvas

    HBRUSH bgBrush = CreateSolidBrush(RGB(10, 14, 24));                    // Create dark navy background brush
    RECT full = { 0, 0, width, height };                                   // Define rectangle covering entire window
    FillRect(memDC, &full, bgBrush);                                       // Paint entire hidden canvas dark navy
    DeleteObject(bgBrush);                                                 // Free background brush from GDI memory

    SetBkMode(memDC, TRANSPARENT);                                         // Make text backgrounds transparent
    HFONT fontBold = CreateFontA(18, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,// Create 18px bold Consolas font
                                 ANSI_CHARSET, OUT_DEFAULT_PRECIS,         // Use standard Windows ANSI character set
                                 CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,   // Use ClearType anti-aliasing for sharp text
                                 DEFAULT_PITCH, "Consolas");               // Monospace font name "Consolas"
    HFONT fontTitle = CreateFontA(22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,// Create 22px bold font for end-screen titles
                                  ANSI_CHARSET, OUT_DEFAULT_PRECIS,        // Standard ANSI character set
                                  CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,  // ClearType smooth edges
                                  DEFAULT_PITCH, "Consolas");              // Monospace font name "Consolas"
    SelectObject(memDC, fontBold);                                         // Set 18px bold font as active drawing font

    int offsetX = 24;                                                      // Left margin in pixels before maze starts
    int offsetY = 58;                                                      // Top margin in pixels (leaves room for HUD)

    char hud[180];                                                         // Buffer to hold top status bar string
    sprintf(hud, "LEVEL: %d   |   SCORE: %d   |   TERMINALS: %d/%d   |   EMP [SPACE]: %d   |   TRACE: %ds", // Format HUD text
            ctx->currentLevel, ctx->player.score,                          // Current level and score values
            ctx->player.terminalsHacked, ctx->player.totalTerminals,       // Terminals hacked out of total
            ctx->player.empCharges, ctx->traceTimer / 30);                 // EMP charges left & timer converted to seconds
    SetTextColor(memDC, RGB(0, 245, 212));                                 // Set HUD text color to bright cyan
    TextOutA(memDC, 24, 18, hud, (int)strlen(hud));                        // Draw HUD text near the top-left

    HBRUSH wallBrush = CreateSolidBrush(RGB(32, 48, 82));                  // Blue-gray brush for maze walls
    HBRUSH nodeBrush = CreateSolidBrush(RGB(0, 210, 255));                 // Cyan brush for collectible data dots
    HBRUSH termBrush = CreateSolidBrush(RGB(255, 195, 0));                 // Yellow brush for terminal ('T') tiles
    HBRUSH exitOpenBrush = CreateSolidBrush(RGB(50, 235, 120));            // Green brush for unlocked exit ('EX')
    HBRUSH exitLockBrush = CreateSolidBrush(RGB(110, 40, 55));             // Dark red brush for locked exit ('EX')

    for (int r = 0; r < GRID_ROWS; r++) {                                  // Loop through every row of the 17-row maze
        for (int c = 0; c < GRID_COLS; c++) {                              // Loop through every col of the 25-col maze
            int x = offsetX + c * TILE_SIZE;                               // Convert grid column to pixel X
            int y = offsetY + r * TILE_SIZE;                               // Convert grid row to pixel Y
            RECT cell = { x + 1, y + 1, x + TILE_SIZE - 1, y + TILE_SIZE - 1 }; // Tile rect with 1px inner gap

            int t = ctx->grid[r][c];                                       // Read tile type stored at (r, c)
            if (t == TILE_WALL) {                                          // If this cell is a wall
                FillRect(memDC, &cell, wallBrush);                         // Draw a solid wall block
            } else if (t == TILE_DATA_NODE) {                              // Else if this cell has a data dot
                RECT dot = { x + 14, y + 14, x + 22, y + 22 };             // Create small 8x8 rect centered in tile
                FillRect(memDC, &dot, nodeBrush);                          // Draw the cyan data dot
            } else if (t == TILE_TERMINAL) {                               // Else if this cell is a hacking terminal
                FillRect(memDC, &cell, termBrush);                         // Fill tile yellow
                SetTextColor(memDC, RGB(15, 15, 20));                      // Set text color to near-black
                TextOutA(memDC, x + 12, y + 9, "T", 1);                    // Draw "T" label inside terminal tile
            } else if (t == TILE_EXIT) {                                   // Else if this cell is the exit
                bool unlocked = (ctx->player.terminalsHacked >= ctx->player.totalTerminals); // Check if all T hacked
                FillRect(memDC, &cell, unlocked ? exitOpenBrush : exitLockBrush); // Green if open, red if locked
                SetTextColor(memDC, RGB(255, 255, 255));                   // Set text color to white
                TextOutA(memDC, x + 8, y + 9, "EX", 2);                    // Draw "EX" label inside exit tile
            }                                                              // End tile type if-else chain
        }                                                                  // End column loop
    }                                                                      // End row loop

    if (ctx->showAiPaths) {                                                // If 'V' BFS path visualization is enabled
        HPEN pathPen = CreatePen(PS_SOLID, 2, RGB(255, 70, 120));          // Create 2px pink line pen
        HPEN oldPen = (HPEN)SelectObject(memDC, pathPen);                  // Select pink pen onto hidden canvas
        for (int i = 0; i < ctx->numGuards; i++) {                         // Loop through every guard
            const Guard *g = &ctx->guards[i];                              // Pointer to current guard
            if (g->pathLen > 0) {                                          // Only draw if BFS found a path
                MoveToEx(memDC, offsetX + g->c * TILE_SIZE + TILE_SIZE / 2,// Start line at guard's center X
                         offsetY + g->r * TILE_SIZE + TILE_SIZE / 2, NULL);// Start line at guard's center Y
                for (int s = 0; s < g->pathLen; s++) {                     // Step through every BFS path node
                    LineTo(memDC, offsetX + g->pathC[s] * TILE_SIZE + TILE_SIZE / 2, // Draw to node center X
                           offsetY + g->pathR[s] * TILE_SIZE + TILE_SIZE / 2);       // Draw to node center Y
                }                                                          // End path step loop
            }                                                              // End if (g->pathLen > 0)
        }                                                                  // End guard loop
        SelectObject(memDC, oldPen);                                       // Restore previous pen
        DeleteObject(pathPen);                                             // Free pink pen from GDI memory
    }                                                                      // End if (ctx->showAiPaths)

    COLORREF gColor = RGB(255, 55, 85);                                    // Default guard color: Red
    if (ctx->player.empFreezeTimer > 0) gColor = RGB(90, 160, 255);        // If EMP active: Blue (frozen)
    else if (ctx->state == STATE_HACKING) gColor = RGB(255, 120, 0);       // If hacking: Orange (2x overdrive speed)

    HBRUSH guardBrush = CreateSolidBrush(gColor);                          // Create brush with chosen guard color
    for (int i = 0; i < ctx->numGuards; i++) {                             // Loop through every guard
        int gx = offsetX + ctx->guards[i].c * TILE_SIZE + 5;               // Guard square left X (5px padding)
        int gy = offsetY + ctx->guards[i].r * TILE_SIZE + 5;               // Guard square top Y (5px padding)
        RECT gr = { gx, gy, gx + TILE_SIZE - 10, gy + TILE_SIZE - 10 };    // Guard square rectangle
        FillRect(memDC, &gr, guardBrush);                                  // Draw the guard
    }                                                                      // End guard draw loop

    HBRUSH playerBrush = CreateSolidBrush(RGB(0, 255, 160));               // Neon green brush for the player
    int px = offsetX + ctx->player.c * TILE_SIZE + 5;                      // Player square left X (5px padding)
    int py = offsetY + ctx->player.r * TILE_SIZE + 5;                      // Player square top Y (5px padding)
    RECT pr = { px, py, px + TILE_SIZE - 10, py + TILE_SIZE - 10 };        // Player square rectangle
    FillRect(memDC, &pr, playerBrush);                                     // Draw the player

    int sideX = offsetX + GRID_COLS * TILE_SIZE + 24;                      // X coordinate where right side panel starts
    SetTextColor(memDC, RGB(255, 255, 255));                               // White text for header
    TextOutA(memDC, sideX, offsetY, "=== CONTROLS ===", 16);               // Draw controls heading
    SetTextColor(memDC, RGB(170, 195, 230));                               // Light blue-gray text for control lines
    TextOutA(memDC, sideX, offsetY + 26, "WASD / Arrows : Move", 20);      // Draw movement hint
    TextOutA(memDC, sideX, offsetY + 48, "SPACE : EMP Freeze", 18);        // Draw EMP hint
    TextOutA(memDC, sideX, offsetY + 70, "V : Show BFS AI Paths", 21);     // Draw BFS toggle hint
    TextOutA(memDC, sideX, offsetY + 92, "E : Map Wall Editor", 19);       // Draw editor toggle hint
    TextOutA(memDC, sideX, offsetY + 114, "R : Restart Level", 17);        // Draw restart hint

    SetTextColor(memDC, RGB(255, 210, 75));                                // Gold text for leaderboard header
    TextOutA(memDC, sideX, offsetY + 160, "=== TOP HACKERS ===", 19);      // Draw leaderboard heading
    for (int i = 0; i < MAX_SCORES; i++) {                                 // Loop through top 5 leaderboard entries
        char row[48];                                                      // Buffer for one leaderboard line
        sprintf(row, "%d. %-9s %5d", i + 1, ctx->leaderboard[i].name, ctx->leaderboard[i].score); // Format rank/name/score
        SetTextColor(memDC, RGB(210, 230, 255));                           // Pale blue text color
        TextOutA(memDC, sideX, offsetY + 186 + i * 24, row, (int)strlen(row)); // Draw row spaced 24px apart
    }                                                                      // End leaderboard loop

    if (ctx->editMode) {                                                   // If Map Editor ('E') is active
        SetTextColor(memDC, RGB(255, 195, 0));                             // Yellow warning text
        TextOutA(memDC, sideX, offsetY + 330, "[MAP EDITOR ACTIVE]", 19);  // Draw editor status badge
        TextOutA(memDC, sideX, offsetY + 352, "Click grid to toggle walls", 26); // Draw click instruction
    }                                                                      // End if (ctx->editMode)

    if (ctx->state == STATE_HACKING) {                                     // If player is hacking a terminal
        RECT box = { sideX - 6, offsetY + 330, sideX + 265, offsetY + 495 }; // Side-panel box (does not cover maze)
        HBRUSH modalBg = CreateSolidBrush(RGB(35, 16, 28));                // Dark red-tinted background brush
        FillRect(memDC, &box, modalBg);                                    // Draw hacking box background
        DeleteObject(modalBg);                                             // Free box brush

        SetTextColor(memDC, RGB(255, 80, 95));                             // Bright red alert color
        TextOutA(memDC, sideX + 4, offsetY + 342, "!! BREACHING TERMINAL !!", 24); // Draw breach title
        SetTextColor(memDC, RGB(255, 195, 0));                             // Yellow warning color
        TextOutA(memDC, sideX + 4, offsetY + 368, "GUARDS AT 2X SPEED!", 19); // Warn player guards sped up

        char seq[48];                                                      // Buffer for password string
        sprintf(seq, "CODE:  %s   [%d/5]", ctx->hackCode, ctx->hackProgress); // Format 5-char code and progress
        SetTextColor(memDC, RGB(0, 255, 170));                             // Bright green code color
        TextOutA(memDC, sideX + 4, offsetY + 404, seq, (int)strlen(seq));  // Draw hacking code

        SetTextColor(memDC, RGB(180, 210, 255));                           // Soft blue hint text
        TextOutA(memDC, sideX + 4, offsetY + 440, "Type W/A/S/D or [SPACE] EMP", 27); // Draw input hint
    } else if (ctx->state == STATE_GAMEOVER || ctx->state == STATE_VICTORY) { // If run ended (win or lose)
        RECT box = { 240, 260, 700, 395 };                                 // Centered modal box over the maze
        HBRUSH modalBg = CreateSolidBrush(RGB(20, 24, 38));                // Dark slate background brush
        FillRect(memDC, &box, modalBg);                                    // Draw modal background
        DeleteObject(modalBg);                                             // Free modal brush

        SelectObject(memDC, fontTitle);                                    // Switch to larger 22px title font
        if (ctx->state == STATE_VICTORY) {                                 // If player won
            SetTextColor(memDC, RGB(0, 255, 150));                         // Green victory color
            TextOutA(memDC, 285, 285, "SYSTEM BREACHED - VICTORY!", 26);   // Draw victory title
        } else {                                                           // Otherwise player lost
            SetTextColor(memDC, RGB(255, 65, 95));                         // Red defeat color
            TextOutA(memDC, 315, 285, "DETECTED - TRACE LOCKED!", 24);     // Draw game over title
        }                                                                  // End win/lose text check
        SelectObject(memDC, fontBold);                                     // Switch back to 18px font
        SetTextColor(memDC, RGB(220, 230, 250));                           // Light gray-white prompt color
        TextOutA(memDC, 340, 335, "Press [R] to Play Again", 23);          // Draw restart instruction
    }                                                                      // End overlay checks

    BitBlt(hdc, 0, 0, width, height, memDC, 0, 0, SRCCOPY);                // Copy whole hidden frame to window at once

    DeleteObject(wallBrush);                                               // Free wall brush
    DeleteObject(nodeBrush);                                               // Free dot brush
    DeleteObject(termBrush);                                               // Free terminal brush
    DeleteObject(exitOpenBrush);                                           // Free open exit brush
    DeleteObject(exitLockBrush);                                           // Free locked exit brush
    DeleteObject(guardBrush);                                              // Free guard brush
    DeleteObject(playerBrush);                                             // Free player brush
    DeleteObject(fontBold);                                                // Free 18px font
    DeleteObject(fontTitle);                                               // Free 22px font
    SelectObject(memDC, oldBmp);                                           // Restore original bitmap to memory DC
    DeleteObject(memBmp);                                                  // Free off-screen bitmap
    DeleteDC(memDC);                                                       // Delete hidden memory device context
}                                                                          // End Render_GameFrame