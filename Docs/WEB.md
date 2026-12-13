# Build and play ViperNode Web

The web edition runs the existing C++ engine in WebAssembly. HTML and CSS display the interface, while JavaScript sends inputs to the engine, reads its state and draws the board. There is no JavaScript rewrite of the game rules and no backend service required for the compiled site.

## 1. Install the tools once

Install Git and Python 3 if you do not already have them. Follow the [official Emscripten SDK instructions](https://emscripten.org/docs/getting_started/downloads.html) for platform prerequisites. On macOS, install Xcode command-line tools if needed (`xcode-select --install`).

Use the SDK version configured for the included CI workflow, 4.0.7. These commands require internet access.

### macOS and Linux (Terminal)

```sh
cd ~
git clone https://github.com/emscripten-core/emsdk.git
cd emsdk
./emsdk install 4.0.7
./emsdk activate 4.0.7
source ./emsdk_env.sh
em++ --version
```

### Windows (Command Prompt)

```bat
cd /d %USERPROFILE%
git clone https://github.com/emscripten-core/emsdk.git
cd emsdk
emsdk.bat install 4.0.7
emsdk.bat activate 4.0.7
emsdk_env.bat
em++ --version
```

If emsdk is already installed, do not clone another copy. Open its directory and activate the SDK. For later terminal sessions, run the environment setup command again (`source ~/emsdk/emsdk_env.sh` on macOS/Linux, or `call %USERPROFILE%\emsdk\emsdk_env.bat` in Windows Command Prompt). Use the same activated terminal to build ViperNode. Return to the project folder after activating the SDK.

## 2. Build and run

Extract the source ZIP and open the project root (the folder with `README.md` and `CMakeLists.txt`).

```sh
python3 Scripts/build_web.py
python3 -m http.server 8000 --bind 127.0.0.1 --directory build-web
```

On Windows Command Prompt, use `python` instead of `python3` if necessary. Open **http://localhost:8000**. The browser should report `C++ / WebAssembly ready`. Select Start game.

`build_web.py` compiles `Game.cpp`, `Snake.cpp`, `GridMap.cpp`, `Pathfinding.cpp` and `WebBridge.cpp` to `engine.mjs` and `engine.wasm`. It copies the HTML, CSS, JavaScript and credits into `build-web/`. Rebuild after editing the source. Stop the local server with Ctrl+C. No npm packages are required to run the game.

## 3. How the two editions share C++

```text
                        C++ game engine
                   Game / Snake / GridMap
                  custom list, queue, stack
                          /         \
                  ConsoleApp       WebBridge
                  Terminal API     WebAssembly
                   Win32/POSIX     JavaScript + Canvas
```

`WebBridge.h` exposes a small C-compatible interface. A browser module owns one C++ `Game` instance. JavaScript sends commands such as `vn_turn`, `vn_step` and `vn_undo`, then reads a JSON snapshot using `vn_state`. The snapshot is copied before the next engine call. JavaScript draws the state but never computes movement, collisions, food placement, ranking or undo itself.

Movement is driven by a single animation-frame loop at the engine's current interval. Long stalls do not trigger a burst of catch-up moves. Switching to a hidden tab pauses play. The canvas scales to the display and preserves square board cells.

## 4. Test the web edition

The native bridge tests run with the existing CMake suite. Optional Node.js 22 and Python Playwright provide web-specific checks:

```sh
node Tests/WebClientTests.mjs
node Tests/PreferencesTests.mjs
node Tests/WebWasmSmoke.mjs build-web
python3 -m pip install playwright
python3 -m playwright install chromium webkit
python3 Tests/WebBrowserSmoke.py --directory build-web --webkit
```

The last two commands may need platform browser dependencies (on Linux, `python3 -m playwright install --with-deps chromium`). The browser test launches a temporary local HTTP server and checks the desktop and mobile layouts, pause, undo, ranking and touch inputs. The Node WebAssembly test requires an actual successful build.

The included GitHub Actions workflow adds a separate web build job that installs the pinned SDK, runs these tests and uploads the static site as a `ViperNode-Web` artifact only if the tests pass. It does not automatically publish anything.

## 5. Hosting later

Once reuse and distribution rights are established, build and test the app and upload **the contents of `build-web/`** to a static host such as GitHub Pages. Keep the JavaScript, `.wasm` and HTML files in the same directory. Use HTTPS and configure the host to serve `.wasm` as `application/wasm` and `.mjs` as JavaScript. No API keys, server database or account system are needed. Do not publish the source or compiled adaptation without resolving the upstream licensing issue in [CREDITS.md](../CREDITS.md).

## Troubleshooting

| Symptom | Fix |
| --- | --- |
| `em++ not found` | Activate the SDK environment in your current terminal. |
| `Unable to load game` | Run the build and serve `build-web/`, not `Web/`. Check the browser console for errors. |
| Browser blocks `file://` | Use the local HTTP server, not a double-click on HTML. |
| Port 8000 already in use | Use 8001 in the server command and browser URL. |
| Scores disappear on reload | Save a completed round, enable site storage and use the same browser/profile and origin. Private mode or clearing site data can remove scores. |


## 6. Installable app and native downloads

Players open the hosted site in a modern browser. They do not need developer tools. The Install button uses the browser's native install prompt where supported, otherwise it explains the platform's install menu. On iPhone/iPad use Safari's Share > Add to Home Screen and enable Open as Web App if available. Android Chrome offers Install app or Add to Home screen. On supported Mac Safari use File > Add to Dock, or install with Chrome/Edge. This is a PWA, not an APK, IPA or App Store release. Install support depends on browser/OS versions.

The service worker precaches the actual compiled site and WebAssembly files. It requires HTTPS or localhost and a successful initial load. Offline readiness is shown on the page. Updates use a build fingerprint and normally activate after previous app windows close. Native archives are not cached. Settings and the ten ranked scores are saved using browser localStorage; they are local to the current origin and profile, not cloud-synced. Clearing site data can remove them. Manual scores are saved using Save score or Play again after a completed round. Sound is synthesized locally and enabled only by a player gesture.

The CI workflow builds Windows x64 and universal macOS (Intel and Apple Silicon) console packages, then attaches the tested archives to the compiled web artifact. Download links only appear if the generated `downloads.json` contains matching packages. Native macOS packages are unsigned/unnotarized and may be blocked; obtain signing/notarization for frictionless distribution. Native packages are console editions, not graphical desktop installers.

To attach existing verified packages locally, put them in `native-packages/` and run `python3 Scripts/attach_downloads.py`. Use `Scripts/package_native.py --help` to package the appropriate native executable on its target OS. A source-only web build advertises no native downloads. After authorized publication, use the `ViperNode-Web` artifact (includes native ZIPs) as the static site's root. The workflow does not publish automatically.

## Release verification

Version 1.4.0 compiled successfully with Emscripten 4.0.7 on the project owner’s Mac. Version 1.4.1 native C++ and JavaScript regression tests passed on Linux. Rebuild and test v1.4.1 with the steps above. Actual gameplay in the browser, mobile installation, offline behavior and native Windows/macOS downloads still require platform verification. This source archive is not a ready-to-install binary release.
