# Build and test ViperNode

Use the quick start in the [README](../README.md) if you only want to play. This guide covers alternative builds and academic submission.

## Requirements

- C++17 compiler: Apple Clang / GCC / Clang on macOS or Linux; MSVC or MinGW-w64 on Windows.
- CMake 3.16 or newer for CMake builds. No third-party C++ libraries are needed.
- An interactive terminal with at least 48 columns by 14 rows. Prefer 80 by 28. On Windows use a modern VT-capable console (Windows Terminal, PowerShell or Command Prompt). Do not use an IDE output panel.

Extract the ZIP first and open the folder containing `CMakeLists.txt`. Use a new build directory when switching generators or compilers.

## macOS / Linux with CMake

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/ViperNode
```

## Windows with CMake

Install Visual Studio Build Tools with Desktop development with C++ and Windows SDK, and install CMake on PATH. Double-click `build-and-run-windows.bat`, or use PowerShell:

```powershell
cmake -S . -B build-windows -DCMAKE_BUILD_TYPE=Release
cmake --build build-windows --config Release
ctest --test-dir build-windows -C Release --output-on-failure
.\build-windows\Release\ViperNode.exe
```

For a single-configuration generator such as MinGW Makefiles, the executable may instead be `build-windows\ViperNode.exe`. If needed, choose the installed compiler generator from `cmake --help`. To explicitly select VS 2022 on an x64 PC, append `-G "Visual Studio 17 2022" -A x64` at configuration time. Other installed Visual Studio versions require their matching generator.

For MSVC without CMake, open the x64 Native Tools Command Prompt and run:

```bat
cl /nologo /std:c++17 /EHsc /O2 /MT /W4 /IHeaders Sources\main.cpp Sources\ConsoleApp.cpp Sources\Terminal.cpp Sources\Game.cpp Sources\GridMap.cpp Sources\Snake.cpp Sources\Pathfinding.cpp /Fe:ViperNode.exe
ViperNode.exe
```

## Testing and submission

CTest runs engine, DSA and keyboard tests. The native Windows build includes an additional Win32 terminal test (skipped if a private console cannot be allocated). To run the optional POSIX integration test on macOS/Linux, use Python 3:

```sh
python3 Tests/ConsoleSmoke.py ./build/ViperNode
```

For memory and undefined-behavior checking with GCC/Clang on macOS/Linux:

```sh
cmake -S . -B build-sanitize -DCMAKE_BUILD_TYPE=Debug -DVIPERNODE_SANITIZERS=ON
cmake --build build-sanitize
ctest --test-dir build-sanitize --output-on-failure
```

The included `.github/workflows/build.yml` builds and tests on Windows, macOS and Linux. Once you have permission to share the adapted code, push it to your GitHub repository and open Actions. After a successful Windows job, download the `ViperNode-Windows` artifact (contains a native ZIP). The `ViperNode-macOS` artifact contains an unsigned universal console build. The MSVC build is configured to link its runtime statically. Verify the executable on the target Windows PC before sending it to your instructor, along with the source and attribution. The source ZIP itself does not contain a Windows executable.

## Troubleshooting

- Compiler not found: install one of the listed toolchains and open its developer terminal, or add the required compiler to PATH.
- Build folder errors: use a fresh folder name if the previous build used another generator or compiler.
- Terminal too small: enlarge the window and restart. The board adapts at startup, not while playing.
- Quit normally with Q or Ctrl+C to restore console modes. Forced termination can bypass cleanup.
- Console scores are session-only, and the leaderboard excludes practice rounds.

## Engine-only build

The core library and C++ web bridge can be built without platform terminal dependencies:

```sh
cmake -S . -B build-core -DVIPERNODE_BUILD_CONSOLE=OFF
cmake --build build-core
ctest --test-dir build-core --output-on-failure
```

The C++ engine can be used by another frontend through `Game`, `queueDirection()`, `step()`, `undo()`, `finishRound()` and its read-only accessors. For WebAssembly compilation and the browser interface, see [WEB.md](WEB.md).
