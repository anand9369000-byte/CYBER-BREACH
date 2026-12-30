@"
# CYBER-BREACH

A 2D tactical stealth-hacking game built in **C** using the **Win32 GDI API**.

## Features
- **BFS Pathfinding AI:** Sentinel guards use Breadth-First Search to find the shortest path around walls.
- **2x Overdrive Hacking:** Guards move at double speed while you type the random 5-key \`WASD\` terminal code.
- **EMP Freeze (\`SPACE\`):** Freezes all guards for 3 seconds (works mid-hack too).
- **Live Map Editor (\`E\`):** Click on the grid to add or remove walls in real time.
- **Persistent Leaderboard:** Top 5 high scores saved to \`scores.dat\` and sorted with **Quick Sort**.
- **Smooth Rendering & Audio:** Double-buffered graphics and non-blocking multithreaded beep audio.

## Controls
- \`WASD\` / \`Arrow Keys\` : Move
- \`SPACE\` : EMP Freeze
- \`V\` : Toggle BFS AI path visualization
- \`E\` : Toggle Map Wall Editor
- \`R\` : Restart Level

## Build & Run (Windows / GCC)
\`\`\`powershell
gcc main.c map_level.c guard_ai.c player_hack.c score_io.c renderer.c -o cyber_breach.exe -O2 -Wall -mwindows -static -lgdi32
.\cyber_breach.exe
\`\`\`

## Team Members
- Anand Srivastava
- Hiten Singh
- Sri Narayan Pandey
- Ishan Singh
- Arnav
"@ | Out-File -FilePath README.md -Encoding utf8