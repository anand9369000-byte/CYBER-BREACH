#include "score_io.h"                                                      // Include function declarations and game structs
#include <stdio.h>                                                         // Include file I/O (fopen, fread, fwrite, sprintf)
#include <string.h>                                                        // Include string/memory helpers (memcpy, strncpy)
#include <stdint.h>                                                        // Include uintptr_t for safe pointer-integer conversion

static void QuickSortScores(ScoreEntry arr[], int low, int high) {         // Sort leaderboard scores from highest to lowest
    if (low >= high) return;                                               // Stop recursion when segment has 0 or 1 items
    int pivot = arr[high].score;                                           // Choose the last element's score as the pivot
    int i = low - 1;                                                       // Index marking the end of scores >= pivot
    for (int j = low; j < high; j++) {                                     // Loop through every element before the pivot
        if (arr[j].score >= pivot) {                                       // Check if current score belongs on the left side
            i++;                                                           // Expand the left (>= pivot) region by 1
            ScoreEntry tmp = arr[i];                                       // Save arr[i] temporarily for swapping
            arr[i] = arr[j];                                               // Move larger score into position i
            arr[j] = tmp;                                                  // Move saved smaller score into position j
        }                                                                  // End if block
    }                                                                      // End for loop
    ScoreEntry tmp = arr[i + 1];                                           // Save the first element after the >= pivot region
    arr[i + 1] = arr[high];                                                // Place the pivot in its final sorted position
    arr[high] = tmp;                                                       // Move the saved element to the end

    QuickSortScores(arr, low, i);                                          // Recursively sort the left half (scores >= pivot)
    QuickSortScores(arr, i + 2, high);                                     // Recursively sort the right half (scores < pivot)
}                                                                          // End QuickSortScores

void Score_LoadLeaderboard(GameContext *ctx) {                             // Load top 5 saved scores from disk
    FILE *fp = fopen("scores.dat", "rb");                                  // Open scores.dat in read-binary mode
    if (!fp) {                                                             // If the file does not exist yet
        for (int i = 0; i < MAX_SCORES; i++) {                             // Loop through all 5 leaderboard slots
            sprintf(ctx->leaderboard[i].name, "GHOST_%d", i + 1);          // Assign default name GHOST_1..GHOST_5
            ctx->leaderboard[i].score = (MAX_SCORES - i) * 300;            // Assign descending starter scores (1500..300)
            ctx->leaderboard[i].level = 1;                                 // Set default level to 1
        }                                                                  // End for loop
        return;                                                            // Exit function since no file existed to read
    }                                                                      // End if (!fp)
    fread(ctx->leaderboard, sizeof(ScoreEntry), MAX_SCORES, fp);           // Read 5 ScoreEntry structs into memory
    fclose(fp);                                                            // Close the binary file
}                                                                          // End Score_LoadLeaderboard

void Score_SaveNew(GameContext *ctx, const char *name) {                   // Save a new player score into the top 5
    ScoreEntry temp[MAX_SCORES + 1];                                       // Create a temporary array holding 6 scores
    memcpy(temp, ctx->leaderboard, sizeof(ScoreEntry) * MAX_SCORES);       // Copy existing top 5 into slots 0..4
    strncpy(temp[MAX_SCORES].name, name, 15);                              // Copy up to 15 chars of player name into slot 5
    temp[MAX_SCORES].name[15] = '\0';                                      // Guarantee the string ends with null terminator
    temp[MAX_SCORES].score = ctx->player.score;                            // Store the player's final score in slot 5
    temp[MAX_SCORES].level = ctx->currentLevel;                            // Store the level reached in slot 5

    QuickSortScores(temp, 0, MAX_SCORES);                                  // Sort all 6 scores from highest to lowest
    memcpy(ctx->leaderboard, temp, sizeof(ScoreEntry) * MAX_SCORES);       // Keep only the top 5 scores back in context

    FILE *fp = fopen("scores.dat", "wb");                                  // Open/create scores.dat in write-binary mode
    if (fp) {                                                              // Make sure the file opened successfully
        fwrite(ctx->leaderboard, sizeof(ScoreEntry), MAX_SCORES, fp);      // Write all 5 structs to disk
        fclose(fp);                                                        // Close the file to flush data safely
    }                                                                      // End if (fp)
}                                                                          // End Score_SaveNew

static DWORD WINAPI BeepThread(LPVOID param) {                             // Background thread function to play Beep()
    uintptr_t packed = (uintptr_t)param;                                   // Cast generic pointer back to integer
    DWORD freq = (DWORD)(packed & 0xFFFF);                                 // Extract lower 16 bits as sound frequency (Hz)
    DWORD dur = (DWORD)((packed >> 16) & 0xFFFF);                          // Shift right 16 bits to extract duration (ms)
    Beep(freq, dur);                                                       // Play the beep on this background thread
    return 0;                                                              // Exit the thread cleanly
}                                                                          // End BeepThread

static void PlayAsyncBeep(DWORD freq, DWORD dur) {                         // Launch Beep() without freezing the game loop
    uintptr_t packed = ((uintptr_t)dur << 16) | ((uintptr_t)freq & 0xFFFF);// Pack duration (high) & frequency (low) into 1 int
    HANDLE h = CreateThread(NULL, 0, BeepThread, (LPVOID)packed, 0, NULL); // Start a new OS thread running BeepThread
    if (h) CloseHandle(h);                                                 // Release thread handle (sound keeps playing)
}                                                                          // End PlayAsyncBeep

void Audio_PlayPickup(void) { PlayAsyncBeep(880, 25); }                    // High short beep when collecting a data dot
void Audio_PlayHackSuccess(void) { PlayAsyncBeep(1350, 70); }              // Higher beep on hack/EMP success
void Audio_PlayAlert(void) { PlayAsyncBeep(320, 110); }                    // Low longer beep on alert or error