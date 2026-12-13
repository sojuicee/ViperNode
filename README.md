# ConsoleSnake v1.1.0

Repaired and refactored C++17 Snake game for a Data Structures and Algorithms project. This release retains the linked-list snake, portals, score, high score, food lifetime and original speed progression concept while separating the game engine from the console. It is a source release, not a web application yet.

## Build on macOS or Linux

Requirements: a C++17 compiler (Apple Clang, Clang or GCC), CMake 3.16 or newer, and an interactive ANSI-compatible terminal. No external C++ libraries are required. On macOS, install the Xcode command-line tools if the compiler is missing (`xcode-select --install`). Install CMake separately if `cmake --version` fails.

Open the extracted `ConsoleSnake-Optimized` folder in VS Code, then open its integrated terminal.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/ConsoleSnake
```

Alternatively, without CMake, from the project folder:

```sh
clang++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -IHeaders Sources/*.cpp -o ConsoleSnake
./ConsoleSnake
```

Use the integrated terminal, not the VS Code Debug Console. At startup, use at least 48 columns by 14 rows (prefer 80 by 28). The board height adapts to the initial terminal size. Restart the app after resizing if necessary.

## Controls

| Key | Action |
|---|---|
| W / S or Up / Down | Menu selection |
| Enter | Start / select, or return to the menu after a game ends |
| WASD / arrow keys | Move |
| P / Space | Pause or resume |
| R | Restart or replay |
| Q | Quit |
| Ctrl+C | Quit and restore terminal |

`@` head, `o` body, `*` food, `O` portal. Top and bottom center portals are linked. Other walls and collisions with the body end the game. Moving into the departing tail is allowed when not growing. Only one valid direction change is accepted per movement tick, and reversing is blocked. Food is worth 50 points and grows the snake by one cell. Every 300 points increases the level up to level 17, retaining the original 260 ms to 38 ms speed table. One food is present at a time. It expires after approximately 10 seconds of simulation time and blinks during the final 3 seconds. It is edible even when hidden. Filling the grid wins the game. High score survives restarts and menu navigation within the same process, but is not saved to disk.

## Test and inspect

```sh
ctest --test-dir build --output-on-failure
./build/snake_tests
# Optional integration test (requires Python 3 and a POSIX pseudo-terminal):
python3 Tests/ConsoleSmoke.py ./build/ConsoleSnake
```

To enable memory and undefined-behavior checks with GCC/Clang:

```sh
cmake -S . -B build-sanitize -DCMAKE_BUILD_TYPE=Debug -DCONSOLESNAKE_SANITIZERS=ON
cmake --build build-sanitize
ctest --test-dir build-sanitize --output-on-failure
```

## Project organization

```text
ConsoleSnake-Optimized/
  Headers/            Public core and terminal interfaces
  Sources/            Game engine and console frontend
  Tests/              Engine, input decoder and integration tests
  CMakeLists.txt      Core library, console executable and tests
  README.md           This guide
  AUDIT.md            Original issues, decisions and verification record
```

- `Point`, `BodyPiece`, `Snake`: coordinate values and linked-list body.
- `GridMap`: indexed occupancy and free-cell pool, plus portals.
- `Food`: food position, remaining simulation lifetime and blink state.
- `Game`: rules, direction queue, movement, collisions, food, score, levels, state and reset.
- `Terminal`: POSIX input, ANSI output and terminal cleanup.
- `ConsoleApp`: menu, presentation and steady-clock scheduling.

## Core API and future web port

The engine has no POSIX or ANSI dependencies. A frontend can construct `Game`, queue a direction, call `step()` at `tickIntervalMs()` intervals, and read the snake body, food, score, grid and status. Pause and reset are explicit. The core does not create a background thread or block waiting for input. `step()` advances exactly one logical tick, including the food timer, and a paused or finished game does not advance. The console uses a monotonic clock and drops accumulated ticks after prolonged stalls rather than causing a movement burst.

```cpp
#include "Game.h"

Game game;
game.queueDirection(Direction::Up);
StepResult result = game.step();
// Render game.snake().body(), game.food(), game.score(), etc.
```

Build the engine without the terminal frontend:

```sh
cmake -S . -B build-core -DCONSOLESNAKE_BUILD_CONSOLE=OFF
cmake --build build-core
ctest --test-dir build-core --output-on-failure
```

Recommended next stage: compile the C++ engine to WebAssembly with Emscripten, expose a small binding API, and render it with an HTML/CSS/JavaScript interface. A JavaScript reimplementation is possible but would duplicate the DSA logic. The browser binding, web UI, Emscripten build, hosting and mobile input are not part of this release.
