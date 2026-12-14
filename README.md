# ViperNode v1.4.2

ViperNode is a Snake game powered by C++ and built for a Data Structures and Algorithms (DSA) course. Eat food, grow, use portals, and avoid collisions. Play yourself or watch the autopilot find a route using breadth-first search.

## Play or install

Once a verified web build is hosted, open its website and select **Start game**. No compiler or development tools are needed by players.

- **Windows and Mac:** Choose Install ViperNode in a supported browser, or download a prebuilt console ZIP when available.
- **Android:** Choose Install app or Add to Home screen in Chrome.
- **iPhone / iPad:** In Safari, choose Share, Add to Home Screen, then Open as Web App if offered.

The web app supports offline play after its files have been cached over HTTPS. This source archive does not contain compiled WebAssembly or native downloads. See [Web setup and publishing](Docs/WEB.md) to build and verify them.

## How to play

| Controls | Action |
| --- | --- |
| WASD, arrows, swipe or touch buttons | Move |
| P / Space | Pause or resume |
| U | Undo a move |
| R | Restart |
| Autopilot | Let the C++ engine plan moves |

Food gives 50 points. Speed increases every 300 points. Top and bottom portals connect. Other walls and your body end the round. Undo and autopilot make a round practice, so it cannot enter the ranked leaderboard. Save a completed score or play again to record it. The web edition remembers ranked scores and settings on your device. Choose a theme, sound and animations in Settings.

## DSA highlights

| Concept | How it is used |
| --- | --- |
| Doubly linked list | Connects the snake's body and reuses its tail node. |
| Queue (FIFO) | Remembers two upcoming turns in order. |
| Stack (LIFO) | Stores up to 32 moves for undo. |
| Insertion sort | Ranks the ten best completed scores. |
| Arrays and vectors | Store speeds, board cells and available positions. |
| Direct addressing and swap-and-pop | Make occupancy checks and cell removal fast. |
| Graph traversal and BFS | Explore legal neighboring cells and portal connections. |
| Path reconstruction and flood fill | Show a shortest static route or choose reachable space. |

Normal manual movement and collision lookup are O(1). BFS takes O(V + E) time and O(V) space, with V board cells and E graph edges. Autopilot replans each move and is not guaranteed to survive. Read the [student DSA guide](Docs/DSA_GUIDE.md) for examples and source links.

## Project breakdown

| Folder | Purpose |
| --- | --- |
| `Headers/`, `Sources/` | Shared C++ engine, data structures and console/web interfaces |
| `Web/` | Browser interface, themes, sound and installable web app |
| `Scripts/` | Web build and native-download packaging |
| `Tests/`, `Docs/` | Tests, learning notes and setup guides |

Developers: [Build the web app](Docs/WEB.md) or [Build the console edition](Docs/BUILD.md). See the [changelog](CHANGELOG.md) for updates and [formatting guide](Docs/FORMATTING.md) for editor settings.

## Inspiration and credit

ViperNode is developed by @joshoucreates_. Adapted from [ConsoleSnake by SmartBoy-BR](https://github.com/SmartBoy-BR/ConsoleSnake) for academic DSA coursework. See [CREDITS.md](CREDITS.md) for attribution and reuse limitations. Upstream permission has not been established.
