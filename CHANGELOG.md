# v1.4.2 — Build and compatibility fixes

- Include the required `<string>` header in the DSA tests for MSVC.
- Restore POSIX terminal modes with `TCSAFLUSH`, retry interrupted restoration, and report failures. This targets Darwin's pending-input behavior.
- Keep strict terminal restoration assertions and report the exact differing settings.
- Update GitHub Actions to Node.js 24-compatible action versions and synchronize release metadata.
- Drain pending PTY output before waiting for the console process to exit.
- Constrain the game arena to its container on narrow screens; strengthen the browser overflow checks against the configured viewport.
- No changes to gameplay, DSA algorithms, stored scores or original attribution.

# v1.4.1 — Branding and source readability

- Updated release labels and web footer credit to @joshoucreates_, retaining original attribution.
- Added a favicon and included it in the offline asset list.
- Reformatted source and added editor/formatter settings. No intended gameplay changes.

# v1.4.0 — Advanced Web & DSA Edition

- C++ BFS pathfinding on the grid graph, portal edges, path reconstruction and reachable-area fallback.
- Autopilot and optional route visualization; assisted rounds are practice.
- Four themes, sound effects, food/score animations, reduced-motion support, mobile swipe controls.
- Local settings and ranked-score persistence; installable PWA and offline cache.
- Native Windows/macOS archive packaging and download availability index.
- Updated student guide, README and browser/native CI tests.
- Source release only: WebAssembly, browser/PWA and native target verification pending.

# ViperNode changelog

## v1.3.0 - Web Application

- Added a responsive HTML/CSS/Canvas interface with desktop keyboard and touch controls, score display, pause, undo, restart and session leaderboard.
- Added a C-compatible bridge and JavaScript adapter for Emscripten WebAssembly. The existing C++ game engine and custom DSA structures are unchanged.
- Added a Python web build helper, Node client and WASM tests, and Playwright browser smoke tests. Extended CI to build and test the web edition and upload the compiled static site.
- Updated README, web build guide, learning notes, console version and attribution.
- Native and JavaScript unit checks passed. Actual WebAssembly compilation and browser verification are pending because Emscripten and local browser access were unavailable. No compiled `.wasm` is included in this source release.

## v1.2.0 - DSA enhancement

- Replaced `std::list` with an owning handwritten doubly linked list. Retained constant-time tail-to-head movement.
- Added a two-turn circular FIFO queue, a 32-move LIFO undo stack and a top-ten session leaderboard using incremental insertion sort.
- Added U to undo (pauses the game). Practice rounds are excluded from ranking. Undo restores the board and current score but not the random generator or historical high score.
- Updated Windows and POSIX keyboard handling, menu, help and automated tests.
- Simplified README and added separate student DSA and build guides in `Docs/`. Retained upstream attribution.
- Retained native platform backends and CI workflow. See AUDIT.md for verification and limitations.

## v1.1.1 - ViperNode branding and native cross-platform console compatibility

### Branding and attribution

- Renamed the academic adaptation from ConsoleSnake to ViperNode while retaining version 1.1.1.
- Updated menu and gameplay titles, help and error text, build targets, CMake flags, executable names, CI artifacts, batch helper, ignore rules, tests and documentation.
- Added explicit original-project attribution in README.md, CREDITS.md and the console menu/help. The original project is ConsoleSnake by SmartBoy-BR (https://github.com/SmartBoy-BR/ConsoleSnake).
- Kept gameplay and engine files unchanged. The upstream name remains only where necessary for attribution or historical accuracy.


### Added

- Native Win32 console input and VT output for modern Windows 10/11. Uses `ReadConsoleInputW`, timed waits, native arrow-key events, WASD and Ctrl+C handling. Enables VT output and disables Quick Edit during play. Restores input/output modes when exiting normally.
- Windows-only integration test for key events, rendering, timeout and mode restoration. The test uses a private console and skips if one cannot be allocated.
- MSVC CMake settings, static MSVC runtime for portable Release builds, and a Windows build/test/run batch file.
- Cross-platform GitHub Actions workflow for Windows, macOS and Linux, including a Windows executable artifact on a successful build/test run.
- README instructions for Windows CMake/MSVC, direct MinGW-w64 and MSVC commands, macOS/Linux builds, and testing.

### Changed

- Guarded POSIX-specific terminal and signal code using `_WIN32`.
- Updated project version, menu and help text to 1.1.1.
- Updated `.gitignore` for Windows build outputs.
- Kept the original v1.1.0 audit as a historical record.

### Unchanged

The engine headers, three engine source files, and original engine test suite are byte-for-byte identical to v1.1.0. The linked-list snake, indexed occupancy/free-cell pool, algorithms, controls, scoring, food timing, portals and levels remain unchanged. The console still requires an interactive terminal and does not support live board resizing. A web build is not included.

### Verification for the original cross-platform revision (before rebranding)

| Check | Result |
|---|---|
| Linux GCC 14.2 Release build | Passed |
| Linux Clang 17 Release build | Passed |
| CTest engine and keyboard suites with both compilers | 2/2 passed for each |
| POSIX interactive PTY smoke test (Linux) | Passed |
| Direct Clang C++17 build and --help | Passed |
| Core-only build and CTest | Passed |
| Linux GCC ASan/UBSan with leak detection | 2/2 passed |
| Windows MSVC/MinGW compile and native test | Not run: no Windows SDK/compiler/runtime in build environment |
| Native macOS build and execution | Not run: Linux build environment |
| GitHub Actions workflow | Included, not executed here |

The archive contains source only. No Windows executable has been created or tested in this environment. Windows and macOS compatibility are implementation targets, not claims of completed native validation. The Windows backend requires VT-capable Windows 10/11. The batch helper requires CMake and a CMake-supported compiler. Closing a terminal window or forcibly terminating the process can bypass cleanup. Confirm the native Windows build and gameplay before submitting a final executable.


### Verification after ViperNode rebranding

| Check (Linux environment) | Result |
|---|---|
| GCC 14.2 and Clang 17 Release CMake builds | Passed |
| Engine and keyboard CTest suites | 2/2 passed on each compiler |
| Interactive POSIX smoke test, including new menu/title and author credit | Passed |
| Core-only build and engine test | Passed |
| Direct Clang C++17 compilation and renamed help output | Passed |
| Engine headers, three core sources, engine and keyboard test sources compared to pre-rebrand v1.1.1 | Byte-for-byte identical |
| Native Windows and macOS builds and runtime | Not run here |

The CMake targets and cache options now use ViperNode names. Start with a fresh build directory rather than reusing a pre-rebrand CMake cache. Previous test and audit records are retained as historical results. No new sanitizer run or remote CI run was performed for the branding-only revision. No upstream reuse permission or trademark clearance has been established.
