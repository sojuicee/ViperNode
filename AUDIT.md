# ViperNode v1.2.0 technical audit

The original audit below is a historical record. References to `std::list`, single pending input and old version names describe the earlier releases, not the current implementation. For current algorithms, see [Docs/DSA_GUIDE.md](Docs/DSA_GUIDE.md).


## Current release verification

Linux environment, GCC and Clang 17:

| Check | Result |
| --- | --- |
| GCC Release build and CTest | 3/3 passed |
| Clang Release build and CTest | 3/3 passed |
| Clang ASan/UBSan with leak detection | 3/3 passed; no reported issues |
| Existing engine regression tests | 8 groups, 1,227,481 checks passed |
| Custom DSA tests | 6 groups including 4,000 randomized move/undo iterations |
| POSIX interactive smoke test | Passed with both compilers; includes undo and leaderboard |
| Core-only CMake build | 2/2 tests passed |
| Direct Clang C++17 build and CLI help | Passed |
| Native Windows and macOS | Not run; CI configuration and Windows tests included |

## Design choices and limitations

- The custom list owns its raw node pointers and deletes them in its destructor; copying is disabled to avoid double deletion. The engine therefore is not copyable. No allocation is needed for normal movement or undo.
- The queue accepts two future turns and rejects a full queue, duplicate turns and reversals relative to the last buffered direction. Pause clears the buffer.
- Undo is bounded to 32 successful moves, pauses the game, restores logical board and score state, clears input and marks the round as practice. It does not restore the PRNG state or free-cell order. Undo after a collision reverses the last successful move, not the failed collision attempt. Historical high score is not rewound.
- The leaderboard stores ten completed ranked scores in the current session. Leaving or restarting a finished ranked round records it once. Practice and abandoned rounds do not count. It does not persist to disk and has no player accounts.
- Windows/macOS native execution remains unverified; no Windows binary or browser build is included. The inherited console backend remains platform-specific, while the core remains platform-independent.
- Upstream reuse permission remains unresolved. Attribution is preserved in the README, CREDITS, main menu and CLI help. No new license is asserted.


# ViperNode — Historical v1.1.0 technical audit

This report records the original v1.1.0 repair under the former name ConsoleSnake. The project was renamed ViperNode in v1.1.1. The upstream reference is SmartBoy-BR/ConsoleSnake. See `CREDITS.md` for provenance and licensing limitations. Version 1.1.1 supersedes its platform-support limitation by adding a Win32 terminal backend. See `CHANGELOG.md` and `README.md` for the current implementation and verification status. The historical v1.1.0 results below are retained for traceability.

## Scope

Reviewed the uploaded ConsoleSnake-main.zip, including ten headers, eleven C++ translation units, both CMake files, README and repository artifacts. Original archive preserved unchanged. The original CMake configuration and direct compilation failed. The repair is a structural refactor because several interconnected systems had only partial implementations. It does not preserve the old public API or exact terminal visuals.

## Findings and repairs

| Original source | Defect or gap | v1.1 resolution |
|---|---|---|
| Sources/CMakeLists.txt | Case mismatch Main.cpp/main.cpp; missing header include directory; unspecified standard | Single root CMake file, C++17, explicit sources, include paths, warning flags, CTest |
| Point.h / Point.cpp | Duplicate definitions; non-const equality and arithmetic; unnecessary custom copy constructor | Small constexpr coordinate value type, const-safe equality/addition; obsolete methods removed |
| Snake.cpp / Snake.h / GridMap.h | Missing MacCompatibility.h, cyclic includes, inaccessible Food vector, inconsistent x-axis movement, incomplete collision/growth | Independent headers and core classes, logical single-cell movement, validated direction queue, implemented growth and collisions |
| GridMap.cpp | Missing helper implementations, unimplemented portals, unqualified thread/chrono without needed headers, fixed 10 ms movement | Indexed grid, bidirectional portals, terminal scheduling based on original speed table |
| Food.h / Food.cpp | Uninitialized const fields, raw-pointer registry, undeclared/undefined timer and spawner functions, no usable food lifecycle | Value-type food owned by Game through optional, random free-cell spawning, lifetime, blink, eating and respawn |
| Timer.cpp / Timer.h | Invalid std::get calls, one decrement per loop instead of actual elapsed time, callback lifetime/mutation risks | Removed global callback scheduler; deterministic engine tick plus steady-clock frontend |
| Stage.cpp / Game.cpp | Stage reuse leaks overwritten grid pointer; UI remains across sessions; unsupported Windows-specific branches; console state placeholder | Value-owned core with explicit reset, POSIX terminal RAII, no raw owning pointers or fake screen reads |
| BodyPiece.cpp / Snake.cpp | Per-segment movement traversal, old head erased instead of departing tail, duplicated head/body/tail state | Single linked list including head and tail; tail node splice; render from authoritative state |
| UI.cpp | Delayed score state, unused speed API, incomplete labels and timing | Immediate score/level/high score from engine; simplified non-blinking console HUD |
| TitleScreen.cpp | Busy loop, repeated termios toggling, arrow overwriting labels and menu state inconsistencies | Buffered menu rendering, poll-based input, persistent decoder, scoped terminal settings |
| Repository | Bundled native binaries, .DS_Store, almost empty README, no tests | Source-only release, updated ignore rules, build guide, regression tests |

## DSA analysis

Let L be snake length, W board width, H board height, and N = W × H. The original movement loop walks all body segments and its self-collision loop walks the body again, both O(L). The original food system is unfinished, so there is no valid measured spawn complexity to compare.

| Operation | Original source | New engine |
|---|---|---|
| Normal movement | O(L) coordinate shifts | O(1), reuse and splice the tail node to the front |
| Self-collision | O(L) list traversal | O(1), indexed occupancy check |
| Growth | Not implemented | O(1), list push_front plus occupancy update |
| Random food spawn | Not implemented | Expected O(1), select from indexed free-cell pool |
| Portal lookup | Not implemented in movement | O(1), coordinate test |
| Initialization/reset | Incomplete state cleanup | O(N + L) |
| Console rendering | Incomplete incremental rendering | O(N + L) full-frame composition |
| Core storage | Linked list plus incomplete food registry | O(N + L) indexed vectors and linked list |

The grid uses a vector of free coordinates and an index vector keyed by y*width+x. An occupied cell has a sentinel index. To remove a free cell, replace it with the last free entry, update the moved entry's index, then pop_back. Releasing appends a coordinate. Both arrays are allocated/reserved during initialization, so normal movement performs no dynamic allocations. Growth may allocate one list node. Random selection uses an unbiased standard distribution; its expected complexity is constant. The complete board is redrawn for correctness and straightforward frontend separation, so total rendered-frame cost is not O(1). These are algorithmic complexity claims, not measured speedup percentages.

## Decisions made without a detailed original specification

- C++17 and the version label 1.1.0 were chosen for the modernization. Original version 1.0 was printed by Stage.cpp.
- Preserve the standard-library doubly linked list (std::list), as used by the original, rather than replace it with an array or invent a custom linked list. Add indexed vectors for efficient occupancy/free-cell management. If the course requires a custom list implementation, confirm that before submission.
- Use 45×21 default logical cells (the original 89×21 interior used two-character horizontal movement), with adaptive height at startup. Console uses one character per logical cell. The original large stage layout, title animation and HUD blinking were simplified, not reproduced exactly.
- Keep the original four initial segments, 50 points per food, 300 points per speed increase, and all 17 original speed intervals. One active food, a 10-second simulation lifetime, a 3-second blink period and automatic replacement were chosen because original spawn/timing behavior was incomplete. A food respawn may randomly pick the same free cell.
- Top/bottom center portals connect to one another. Side walls and other border positions cause game over. Collision with the departing tail is legal during non-growth moves.
- Added pause, replay, quit, full-board win and input validation. Session-only high score is intentional. No persistence, audio, networking, web deployment or mobile UI is implemented.
- Console targets macOS/Linux POSIX terminals. The core is platform-independent C++17. Windows native console support and live terminal resizing are not implemented. Browser/WASM build remains the next phase.

## Verification

Automated tests include eight engine groups: movement and direction buffering, wall/body collision, both portals and portal disabling, food/growth/expiry/pause/reset, full-board victory and level progression, all speed levels and the minimum speed cap, grid/config validation, and 15,000 randomized steps with invariant checks. Separate keyboard tests cover split ANSI sequences, alternate arrow forms, WASD, menu commands and unsupported escape sequences. The optional Python PTY test exercises menu selection, pause, restart, game over, quit, SIGINT and terminal mode restoration.

Results in the Linux build environment: GCC 14.2 and Clang 17 release builds passed with warning flags enabled. The two CTest suites passed; the engine executable reported 1,227,376 invariant/behavior checks on the GCC run. The final ASan/UBSan run with leak detection passed both CTest suites, and the core-only build passed its engine suite. The direct Clang build also succeeded. The count can vary across standard libraries because random distributions may differ. The PTY smoke test passed on Linux. Native Apple Silicon execution, Windows, browser compilation and real user playtesting have not been performed. No test suite proves all future inputs or environments bug-free.
