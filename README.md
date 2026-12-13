# ViperNode v1.2.0

ViperNode is a classic Snake game built in C++ for a Data Structures and Algorithms (DSA) course. Eat food, grow your snake, use portals and avoid collisions. It also demonstrates how data structures can make a real game faster and easier to manage.

**Platforms:** Windows 10/11, macOS and Linux. This is the console source release, not a web app or a prebuilt executable.

## Quick start

Extract the ZIP and open the project folder in VS Code or a terminal. Use a C++17 compiler and an interactive terminal (preferably 80 columns by 28 rows).

### Windows

Install [Visual Studio Build Tools](https://visualstudio.microsoft.com/downloads/) with **Desktop development with C++** and [CMake](https://cmake.org/download/). Double-click `build-and-run-windows.bat` to build, test and launch ViperNode.

If you already have MinGW-w64 GCC, you can build directly in PowerShell:

```powershell
g++ -std=c++17 -O2 -IHeaders Sources/main.cpp Sources/ConsoleApp.cpp Sources/Terminal.cpp Sources/Game.cpp Sources/GridMap.cpp Sources/Snake.cpp -o ViperNode.exe
.\ViperNode.exe
```

### macOS / Linux

On macOS, install the compiler with `xcode-select --install` if needed. On Linux, use Clang or replace `clang++` below with `g++`.

```sh
clang++ -std=c++17 -O2 -IHeaders Sources/*.cpp -o ViperNode
./ViperNode
```

For CMake, testing, troubleshooting and generating a Windows executable through GitHub, see the [build guide](Docs/BUILD.md).

## How to play

| Key | Action |
| --- | --- |
| WASD / arrows | Move / navigate menu |
| Enter | Select / return to menu after a round |
| P / Space | Pause or resume |
| U | Undo the last successful move (up to 32) |
| R | Restart |
| Q | Quit |

- `@` is your head, `o` is your body, `*` is food, and `O` is a portal.
- Each food gives 50 points. The game speeds up every 300 points. Food expires after about 10 seconds of game time.
- The top and bottom portals connect. Other walls and your own body end the round.
- Undo pauses the game and turns the round into practice. Resume with P. Practice rounds do not enter the leaderboard.
- View the top 10 completed ranked rounds from the main menu. The session best includes practice scores. All scores reset when you close the game.

## DSA highlights

| Topic | What it does in ViperNode |
| --- | --- |
| Custom Doubly Linked List | Connects the snake's body segments and moves them efficiently. |
| Custom Queue (FIFO) | Remembers up to two turns and processes them in order. |
| Custom Stack (LIFO) | Remembers the last 32 moves so you can undo them. |
| Insertion Sort | Ranks the ten best completed scores. |
| Arrays and Vectors | Store speeds, board occupancy and available cells. |
| Direct Addressing | Checks whether a grid cell is occupied instantly, without scanning the snake. |
| Swap-and-Pop | Removes an available cell without shifting the entire array. |
| Randomized Selection | Places food on a randomly selected free cell. |

[Read the DSA learning guide](Docs/DSA_GUIDE.md) for diagrams, source links, examples and Big O analysis. The linked list, queue and stack are handwritten, not wrappers around the corresponding STL containers.

## Project breakdown

| Location | Contents |
| --- | --- |
| `Headers/` | Data structures and game interfaces |
| `Sources/` | Game rules, console display and keyboard input |
| `Tests/` | Gameplay, data structure and keyboard tests |
| `Docs/` | Build and DSA learning guides |
| `CMakeLists.txt` | Build configuration |

## Inspiration and credit

Adapted from [ConsoleSnake by SmartBoy-BR](https://github.com/SmartBoy-BR/ConsoleSnake) for academic DSA coursework. ViperNode extends that work with optimizations, cross-platform support and custom DSA implementations. See [CREDITS.md](CREDITS.md) for attribution and reuse limitations. Upstream permission has not been established.

[Changelog](CHANGELOG.md) · [Technical audit](AUDIT.md)
