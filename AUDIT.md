# ViperNode v1.4.2 release verification

## CI findings and fixes

- Windows: MSVC reported C2039/C3861 for `std::to_string` in `Tests/DsaTests.cpp`; explicit `<string>` inclusion fixes the missing declaration. Remaining diagnostics in the supplied log cascade from that error.
- macOS: universal compilation and CTest succeeded, but the POSIX smoke test failed its exact terminal-mode restoration assertion. Darwin's XNU tty code sets PENDIN when returning to canonical mode unless the flush operation is used. The destructor now uses TCSAFLUSH, retries EINTR, and attempts immediate restoration if that fails. The exact cause on the runner remains a hypothesis until rerun because its original log did not print differing fields.
- The smoke test checks that interactive input is enabled and reports all differing terminal attributes after exit; no assertion is suppressed. Normal quit and signal exit remain covered.
- Actions updated to Node.js 24-compatible versions: checkout v5, setup-node v5, setup-python v6, upload-artifact v6, download-artifact v7. No automatic deployment enabled; native builds still gate the packaged web artifact.

## Verified for v1.4.2 (Linux)

- GCC and Clang Release builds: all five CTest suites passed on each.
- POSIX interactive smoke test passed with both compilers, including strict terminal restoration and SIGINT.
- JavaScript client and preference tests passed. Release metadata and favicon tests passed.
- Core gameplay and DSA sources unchanged. Existing browser storage keys, creator branding, formatting configuration, and upstream attribution retained.

## Pending verification

- The revised Windows/MSVC build, macOS terminal behavior and native packaging must pass a new GitHub Actions run. Linux testing cannot verify those platform fixes.
- Emscripten is not installed here; actual v1.4.2 WASM, Chromium/WebKit, PWA and real-device execution remain pending. The previous CI run skipped web because of native failures.
- No compiled executable or WASM is bundled. Original upstream reuse permission is unresolved; do not publish without authorization.

## v1.4.2 follow-up: responsive layout

- The owner’s GitHub Actions run #3 passed Windows, macOS and Ubuntu builds, native packaging, Emscripten compilation, WASM tests and the Chromium browser checks. The WebKit iPhone overflow assertion failed; the final web artifact was not uploaded.
- Reproduced the original layout overflow in local Chromium using the actual HTML and CSS with representative ready-state text and canvas sizing. The 200px minimum arena height combined with the 45:23 aspect ratio expanded the auto width to about 391px. At a 390px viewport, the document scroll width was 417px.
- Set the arena width to 100% to retain the minimum height without widening the containing panel. No clipping or global overflow hiding was added.
- Static layout checks in Chromium passed at 320, 375, 390, 414, 560, 768, 920 and 1440px after the change. The browser smoke test now uses the configured viewport and document client width, checks the arena boundary, adds a 320px check and repeats the check when paused.
- WebKit is not installed in this environment and the full WASM browser integration test was not rerun locally. The updated GitHub Actions run is needed to verify the actual iPhone emulation and final web artifact.

## Historical v1.4.1 verification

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
