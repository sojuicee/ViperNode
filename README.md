# ViperNode v1.1.1

ViperNode (formerly ConsoleSnake) is a repaired and refactored C++17 Snake game for a Data Structures and Algorithms project. This release retains the linked-list snake, portals, score, high score, food lifetime and original speed progression concept while separating the game engine from the console. It is a source release, not a web application yet. Version 1.1.1 adds a native Windows 10/11 console backend while retaining the macOS/Linux backend. The C++ game engine and gameplay rules are unchanged.

## Inspiration and reference

ViperNode is based on and inspired by [ConsoleSnake](https://github.com/SmartBoy-BR/ConsoleSnake), a C++ game developed by [SmartBoy-BR](https://github.com/SmartBoy-BR). It was adapted for academic DSA coursework, with subsequent debugging, algorithmic optimization, cross-platform support and testing. The original developer retains credit for the original implementation. See [CREDITS.md](CREDITS.md) for a detailed acknowledgment and licensing limitations.

No explicit upstream license was found in the supplied archive or on the upstream repository's main page. Attribution is not permission to redistribute. Verify reuse rights before sharing or publicly deploying the adapted code, and disclose the original source to your instructor.

## Quick start for project submission

Extract the ZIP before opening the project. If upgrading from the former ConsoleSnake project, use a fresh build directory because CMake target names and cache options have changed. Open the extracted folder in VS Code or use a normal terminal. There are no third-party C++ library dependencies. A C++17 compiler is required to build from source. The archive does not contain precompiled executables.

| Operating system | Build tools | Terminal |
|---|---|---|
| Windows 10/11 | Visual Studio 2022 Build Tools (MSVC) and CMake, or MinGW-w64 GCC | Windows Terminal, PowerShell or Command Prompt |
| macOS | Apple Clang (Xcode command-line tools), optional CMake | Terminal or VS Code integrated terminal |
| Linux | GCC or Clang, optional CMake | Interactive ANSI-compatible terminal |

## Build on Windows (recommended: MSVC + CMake)

1. Install [Visual Studio 2022 Build Tools](https://visualstudio.microsoft.com/downloads/) with the **Desktop development with C++** workload, including a Windows SDK. Install [CMake](https://cmake.org/download/) and add it to PATH if it is not already available.
2. Extract the archive. Open a terminal in the extracted `ViperNode-v1.1.1` folder. The VS Code integrated terminal is suitable when the required tools are available.
3. Double-click `build-and-run-windows.bat` to configure, build, test and launch the game. Alternatively, use the following commands in PowerShell or Command Prompt:

```powershell
cmake -S . -B build-windows -G "Visual Studio 17 2022" -A x64
cmake --build build-windows --config Release
ctest --test-dir build-windows -C Release --output-on-failure
.\build-windows\Release\ViperNode.exe
```

The example targets an x64 Windows PC. If you use another Visual Studio release, omit the explicit generator and architecture flags and let CMake select its installed default, or choose the matching generator from `cmake --help`. Use a new build folder if switching compilers or generators.

### Windows without CMake (MinGW-w64)

If you already have a working MinGW-w64 C++17 toolchain on PATH, open PowerShell or Command Prompt and run the following from the project root. `g++ --version` should work first. This command lists files explicitly so it does not rely on Windows shell wildcard expansion.

```powershell
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -IHeaders Sources/main.cpp Sources/ConsoleApp.cpp Sources/Terminal.cpp Sources/Game.cpp Sources/GridMap.cpp Sources/Snake.cpp -o ViperNode.exe
.\ViperNode.exe
```

### Windows without CMake (MSVC)

Open **x64 Native Tools Command Prompt for VS 2022**, navigate to the extracted folder, then run:

```bat
cl /nologo /std:c++17 /EHsc /O2 /MT /W4 /IHeaders Sources\main.cpp Sources\ConsoleApp.cpp Sources\Terminal.cpp Sources\Game.cpp Sources\GridMap.cpp Sources\Snake.cpp /Fe:ViperNode.exe
ViperNode.exe
```

MinGW and MSVC are alternatives. You do not need both. If `g++`, `cl`, or `cmake` is not recognized, install the corresponding build tools or open the correct developer terminal. The executable must run in an interactive Windows console supporting virtual terminal output. WSL is not required. Use a modern Windows 10/11 terminal (not an IDE output panel, pipe, or legacy console).

## Build on macOS or Linux

Requirements: a C++17 compiler (Apple Clang, Clang or GCC), CMake 3.16 or newer for the CMake workflow, and an interactive ANSI-compatible terminal. No external C++ libraries are required. On macOS, install the Xcode command-line tools if the compiler is missing (`xcode-select --install`). Install CMake separately if `cmake --version` fails.

Open the extracted `ViperNode-v1.1.1` folder in VS Code, then open its integrated terminal.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/ViperNode
```

Alternatively, without CMake, from the project folder:

```sh
clang++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -IHeaders Sources/*.cpp -o ViperNode
./ViperNode
```

Use the integrated terminal, not the VS Code Debug Console. At startup, use at least 48 columns by 14 rows (prefer 80 by 28). The board height adapts to the initial terminal size. Restart the app after resizing if necessary. This also applies to Windows. Quit with Q or Ctrl+C to restore terminal modes. Forced termination or closing the terminal window may bypass cleanup.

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
./build/vipernode_tests
# Optional integration test (requires Python 3 and a POSIX pseudo-terminal):
python3 Tests/ConsoleSmoke.py ./build/ViperNode
```

On Windows with the recommended CMake build:

```powershell
ctest --test-dir build-windows -C Release --output-on-failure
```

The Windows-only console integration test allocates a private console, injects native key events, checks keyboard mappings and verifies restored input/output modes. It is reported as skipped if a private console cannot be allocated. The POSIX Python smoke test is for macOS/Linux only. A GitHub Actions workflow in `.github/workflows/build.yml` is ready to build and test on all three operating systems after the repository is pushed. After a successful Windows job, download the `ViperNode-Windows` artifact from the workflow run in the repository’s Actions tab. The MSVC CMake build links the Visual C++ runtime statically, so its Release executable is intended to be shareable without a separate Visual C++ Redistributable installation. It still requires a compatible Windows OS and CPU architecture. For academic submission, send the source ZIP and the tested Windows executable together if your professor permits binary submissions.

To enable memory and undefined-behavior checks with GCC/Clang on macOS/Linux:

```sh
cmake -S . -B build-sanitize -DCMAKE_BUILD_TYPE=Debug -DVIPERNODE_SANITIZERS=ON
cmake --build build-sanitize
ctest --test-dir build-sanitize --output-on-failure
```

## Project organization

```text
ViperNode-v1.1.1/
  Headers/            Public core and terminal interfaces
  Sources/            Game engine and console frontend
  Tests/              Engine, input decoder and integration tests
  CMakeLists.txt      Core library, console executable and tests
  README.md           This guide
  AUDIT.md            Original issues, decisions and verification record
  CHANGELOG.md        Version 1.1.1 changes and verification status
  CREDITS.md          Original project attribution and licensing notes
  build-and-run-windows.bat  Windows CMake build/test/run helper
  .github/workflows/   Cross-platform CI workflow
```

- `Point`, `BodyPiece`, `Snake`: coordinate values and linked-list body.
- `GridMap`: indexed occupancy and free-cell pool, plus portals.
- `Food`: food position, remaining simulation lifetime and blink state.
- `Game`: rules, direction queue, movement, collisions, food, score, levels, state and reset.
- `Terminal`: native Win32 console events on Windows, POSIX input on macOS/Linux, ANSI/VT rendering and scoped terminal cleanup.
- `ConsoleApp`: menu, presentation and steady-clock scheduling.

## Verification status and limitations

Version 1.1.1 was built and tested in Linux. The ViperNode branding revision retains the same version number and game engine. Windows and macOS builds and native execution still require verification on those operating systems. Windows integration tests and cross-platform CI are included but were not executed on Windows here. See `CHANGELOG.md` for the exact checks performed. No web build, persistent high scores, or live resizing are included. The snake body uses `std::list`, as in the original academic project. Confirm whether your instructor requires a hand-written linked list.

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
cmake -S . -B build-core -DVIPERNODE_BUILD_CONSOLE=OFF
cmake --build build-core
ctest --test-dir build-core --output-on-failure
```

Recommended next stage: compile the C++ engine to WebAssembly with Emscripten, expose a small binding API, and render it with an HTML/CSS/JavaScript interface. A JavaScript reimplementation is possible but would duplicate the DSA logic. The browser binding, web UI, Emscripten build, hosting and mobile input are not part of this release.
