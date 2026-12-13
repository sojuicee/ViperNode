# ViperNode v1.4.1 release verification

This patch changes branding, formatting and favicon assets. It retains the v1.4.0 gameplay, C++ DSA engine, local storage keys, and install/download behavior.

## Verified for v1.4.1 (Linux)

- GCC Release build and all five CTest suites passed.
- Interactive POSIX console smoke test passed.
- Both JavaScript test suites and syntax checks passed.
- JavaScript parsed syntax trees match v1.4.0 after the intended version and cache asset changes. CSS rule ordering and values are unchanged. Python parsed syntax trees match after version changes.
- Two release metadata and favicon tests passed. Native package and service-worker fingerprint fixture checks passed with synthetic input files only.
- The source was formatted using clangd's clang-format engine, the local TypeScript printer and additional layout formatting, PostCSS, and Python AST-based formatting. Prettier and Black packages could not be fetched here. Configurations are included for future editor use, but exact Prettier/Black conformance was not verified. Generated build files are excluded.

## Pending

- v1.4.0 compiled successfully on the project owner's macOS system. The v1.4.1 WebAssembly build and runtime are not tested in this environment. Actual browser layout and mobile installation remain unverified. Native Windows/macOS packages are not included.
- The footer uses the current version (1.4.1) rather than the example's 1.4.0. Creator attribution does not replace original ConsoleSnake credit. Reuse permission remains unresolved.

## Historical v1.4.0 verification

Baseline: v1.3.0 source archive. Existing console controls and custom DSA ADTs retained. New gameplay planning runs in C++, not JavaScript. Manual movement and occupancy remain O(1); BFS/fallback planning is O(V+E) time and O(V) auxiliary space. The snapshot recomputes the planned route when autopilot is active. No claim of guaranteed autopilot survival.

## Verified locally (Linux)

- GCC Release: 5/5 CTest suites (core, custom DSA, keyboard, bridge and pathfinding).
- Clang Release: 5/5 CTest suites.
- Pathfinding test includes portal/non-portal shortest paths, forbidden reversal, no legal move, fallback, deterministic food consumption, assisted ranking exclusion and seeded simulations.
- POSIX terminal smoke test: menu, gameplay, undo, pause, leaderboard, signal handling and terminal restoration.
- Clang ASan/UBSan Debug: core, custom DSA, keyboard and bridge suites passed. The long pathfinding sanitizer suite did not finish before the execution timeout, so a full sanitizer pass is not claimed.
- Static HTML ID references, icon dimensions, manifest, workflow YAML and native package/index script tests with synthetic fixtures passed. These fixtures are not native executables and are not included in the release.
- Node JavaScript adapter and preferences tests: pass; score validation, blocked/corrupt storage and settings round-trip.

## Pending verification

- Emscripten is not installed and the SDK download host could not resolve. The actual WASM module is not included in this source archive.
- Chromium navigation to local HTTP was blocked by administrator policy. No actual browser, mobile, installation, offline or sound test is claimed. CI includes Chromium and WebKit tests for the compiled module.
- Windows/macOS native compilation and package generation are not verified here. The included CI must build and test on those targets before the archives appear on a hosted site. No unsigned or unverified executable is bundled.
- iOS/Android support is PWA-based, not native app store packages. Real-device verification is still needed.
- Upstream licensing permission remains unresolved. See CREDITS.md. No automatic deployment or public redistribution is enabled.

## Design decisions

Forest, Midnight, Rose, Classic Light themes. Sound off by default; respect reduced-motion settings. Saved rankings are browser-local, not synchronized across devices. Assisted rounds cannot rank. The console continues to use session scores. Native packages provide the terminal edition, while the PWA provides the graphical edition. The native macOS build is unsigned/unnotarized.
