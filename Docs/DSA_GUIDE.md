# Learn DSA with ViperNode

Version 1.4.2 | Student learning notes

DSA stands for Data Structures and Algorithms. A data structure organizes information. An algorithm is a sequence of steps that solves a problem. ViperNode uses both to control the snake, handle keyboard input, undo moves and rank scores. Both the terminal and web editions use the same handwritten C++ data structures. WebAssembly runs those C++ algorithms in the browser; JavaScript only connects controls and renders snapshots.

## 1. Doubly linked list: the snake

**Source:** [DoublyLinkedList.h](../Headers/DoublyLinkedList.h), [Snake.h](../Headers/Snake.h), [Snake.cpp](../Sources/Snake.cpp)

Every body segment is a node containing a coordinate and two links: one to the previous node and one to the next node. The class owns its nodes, creates them with `new`, and deletes them when removed or destroyed. Copying is disabled to prevent accidental shared ownership.

```text
Before: Head [A] <-> [B] <-> [C] <-> [D] Tail
After:  Head [D] <-> [A] <-> [B] <-> [C] Tail
```

When the snake moves without eating, the old tail node is reused as the new head. Only a few links and the node's coordinate change. This takes O(1) time and requires no new allocation. Eating inserts a new head instead. Undo reverses the relinking or deletes the extra head if the snake grew.

The list exposes forward iteration to the renderer, but its internal nodes have both previous and next pointers. `push_front`, `push_back`, `pop_front`, `moveBackToFront`, `moveFrontToBack` and `clear` are implemented manually. Unlike v1.1.1, it does not use `std::list`.

**Try it:** Start a game and move several times. Notice that length stays unchanged until you eat food. Read `moveBackToFront()` to see how that works.

## 2. Queue ADT: keyboard turns

**Source:** [BoundedQueue.h](../Headers/BoundedQueue.h), [Game.cpp](../Sources/Game.cpp)

A queue follows FIFO (first in, first out), like a line of people waiting for service. ViperNode uses a handwritten circular array queue with room for two future turns.

```text
Moving right: press Up, then Left
Queue: [Up] [Left]
Tick 1: Up   | Queue: [Left]
Tick 2: Left | Queue: []
```

Each tick takes at most one queued direction. A new turn is checked against the most recently queued direction (or the current heading if the queue is empty). Reversals and duplicate directions are rejected. A full queue ignores new turns. Pausing, undoing, restarting or crashing clears it.

The circular buffer uses a head index and size rather than moving every item. Both enqueue and dequeue are O(1). This is a custom Queue ADT, not `std::queue`.

**Try it:** At low speed, tap Up and Left quickly while moving right. The game takes the two turns on separate ticks.

## 3. Stack ADT: undo movement

**Source:** [BoundedStack.h](../Headers/BoundedStack.h), [Game.h](../Headers/Game.h), [Game.cpp](../Sources/Game.cpp)

A stack follows LIFO (last in, first out), like removing the top book from a pile. ViperNode records each successful movement as a small undo record: previous tail position, direction, food and its timer, score and whether the snake grew.

```text
Top -> [Move 3]  <- undo this first
       [Move 2]
       [Move 1]
```

Press U to pop and reverse one movement. The game restores the snake, occupancy, food, timer and current score, then pauses. Resume with P. A crash itself is not a movement, so undo after a crash rewinds the last successful tick. Undo after a win is also possible until the round is finalized. No new records are created by pausing or a failed move.

The fixed-capacity circular stack holds the newest 32 moves. It overwrites the oldest record when full, supports repeated undo, and is cleared on reset or round finalization. No `std::stack` or full board copies are used. Push/pop and reverse movement take O(1).

Undo is a practice feature, not a deterministic replay system. It clears buffered inputs and does not rewind the random-number generator or internal ordering of free cells. Future random food may differ. The session high score is a historical peak and is not rewound; a round using undo is excluded from the ranked leaderboard.

**Try it:** Eat food, press U and see the snake shrink and your current score return to its previous value.

## 4. Insertion sort: leaderboard

**Source:** [Leaderboard.h](../Headers/Leaderboard.h), [ConsoleApp.cpp](../Sources/ConsoleApp.cpp)

The leaderboard maintains a sorted array of the ten best completed ranked rounds in descending score order. A score is inserted by shifting smaller scores one position to the right, then placing the new score in the open slot. This is the insertion step of insertion sort, applied incrementally because the existing entries are already sorted.

```text
Existing: [300, 150, 50]
New score: 200
Shift 50 and 150 right.
Result:   [300, 200, 150, 50]
```

Equal scores preserve arrival order. If the board is full, a new score must beat the lowest entry to be inserted. Scores are recorded once when a completed round is left or restarted. Abandoned rounds and practice rounds are excluded. The leaderboard is local to the current game session and is cleared on exit. No `std::sort` is used for ranking.

An insertion costs O(k) in the worst case for k leaderboard entries. Building a sorted list by repeated insertion costs O(k²) in general. Here k is capped at ten, so the work and memory are bounded constants relative to game size.

**Try it:** Finish several rounds, return to the menu and open Leaderboard. Compare how the scores are ordered regardless of which round was played first.

## 5. Arrays, vectors and grid mapping

**Source:** [GridMap.h](../Headers/GridMap.h), [GridMap.cpp](../Sources/GridMap.cpp), [Game.cpp](../Sources/Game.cpp)

The game uses `std::array` for the 17 speed intervals and fixed buffers, and `std::vector` for the board's indexed free-cell set. The board is logically two-dimensional, but occupancy uses a one-dimensional array. The formula is `index = y * width + x`.

Example: on an eight-column board, coordinate (4, 2) maps to index 20. Reading this position directly is called direct addressing. It avoids searching through every snake segment to check for collisions.

The two vectors work together: `free_` stores free coordinates and `index_` stores their locations in `free_` or an occupied marker. When removing a free cell, the last element is copied into the removed slot, its index is updated, and the last element is popped. This is swap-and-pop.

```text
Remove B from [A, B, C, D]
Replace B with D, update D's index, pop the last slot.
Result: [A, D, C]
```

No sorting of free cells is required. Both occupancy updates and lookup take O(1). The vector capacity is reserved when the board is created, so returning cells does not require reallocation during play.

## 6. Randomized food and collision detection

**Source:** [Game.cpp](../Sources/Game.cpp), [GridMap.cpp](../Sources/GridMap.cpp)

The food algorithm chooses an index uniformly from the free-cell vector using `std::mt19937` and `std::uniform_int_distribution`. It cannot place food on the snake. Selection is expected O(1), even near a full board. The game checks for an empty free-cell pool to detect a win.

For collisions, the engine checks the next coordinate against the board boundaries and occupancy array. It allows movement into a departing tail cell when not growing. Portals map the top and bottom center entries to their corresponding exit cells. These checks take O(1).

The console renderer traverses the snake list and writes the grid. This is linear in the number of snake segments plus board cells, not constant time.

## 7. Complexity reference

Big O describes how the amount of work grows with input size. Here n = snake length, N = total board cells, and k = leaderboard capacity (10).

| Operation | Time |
| --- | --- |
| Normal movement / growth | O(1) |
| Head / tail access | O(1) |
| Direction enqueue / dequeue | O(1) |
| Undo history push / pop and reversal | O(1) |
| Wall / self-collision check | O(1) |
| Occupy / release cell | O(1) |
| Random free-cell selection | Expected O(1) |
| Leaderboard insertion | O(k) |
| Traverse snake / clear linked list | O(n) |
| Reset board and snake | O(N + n) |
| Render full frame | O(N + n) |

Total engine space is O(N + n + h + q + k), where h = undo capacity (32) and q = direction capacity (2). With fixed h, q and k, this simplifies to O(N + n), or O(N) since n cannot exceed N. Full-frame rendering uses additional O(N) memory. These are theoretical algorithm bounds, not measured frame rates.

## 8. What is and is not implemented

The handwritten ADTs are the doubly linked list, circular-buffer queue and bounded stack. The leaderboard implements incremental insertion sort. Arrays, vectors and the pseudorandom generator use standard C++ facilities. The finite state machine (`GameStatus`) controls playing, paused, game over and won states. Linear traversal, coordinate mapping and input validation are supporting algorithmic techniques.

Trees, heaps, DFS, recursion, binary search, merge sort and quicksort are not implemented. Graph traversal and BFS are now implemented in v1.4.0. There is no need to add them unless they solve a meaningful gameplay problem.

## 9. Student exercises

1. Trace the previous and next pointers when the tail is moved to the head.
2. Explain why accepting two turns at once does not reverse the snake in one tick.
3. Explain why undo is LIFO and the turn buffer is FIFO.
4. Insert score 175 into `[300, 200, 100]` by hand.
5. Explain why direct addressing makes collision checks independent of snake length.
6. Compare the memory cost of saving full board snapshots against the small undo records used here.

Run the tests in [the build guide](BUILD.md). The [DSA tests](../Tests/DsaTests.cpp) exercise node relinking, queue order, stack overflow, sorting, undo and randomized movement. The original inspiration remains [ConsoleSnake by SmartBoy-BR](https://github.com/SmartBoy-BR/ConsoleSnake); see [credits](../CREDITS.md).


## 10. Advanced DSA: graph traversal and autopilot

**Source:** [Pathfinding.h](../Headers/Pathfinding.h), [Pathfinding.cpp](../Sources/Pathfinding.cpp), [Game.cpp](../Sources/Game.cpp)

The board is an implicit graph. Every cell is a vertex. A legal move connects it to a neighboring vertex. The top and bottom portals also connect two cells. There is no separate adjacency matrix: the four possible neighbors are generated when a vertex is visited.

Breadth-first search (BFS) uses a vector with a moving read index as its FIFO worklist. A parent array marks visited cells and stores the predecessor of each cell. The first direction cannot reverse the snake. Current body cells are treated as obstacles, except the vacating tail may be a legal first step. When BFS reaches the food, following the parent links backward and reversing that sequence produces a shortest route on this static graph. The website can display that route and the number of expanded cells.

If food is unreachable, flood-fill searches estimate the reachable area from each legal immediate move. Autopilot chooses a move with the largest estimated area, using deterministic direction order to break ties. It replans after every move. If no legal move exists, the game ends under its normal collision rules.

Example: the head is at the top-center portal and food at the bottom-center portal. With portals enabled, BFS finds a one-move route rather than crossing the board. Without portals, it must find another route. This demonstrates the effect of graph edges on shortest paths.

With V cells and E legal neighbor edges, BFS and the constant number of fallback flood fills take O(V + E) time and O(V) auxiliary space. Since each cell has at most four outgoing edges, E is O(V). Normal manual movement remains O(1); autopilot adds O(V) planning per step. The web snapshot can perform another search to visualize the next planned route.

**Limitations:** the snake changes shape, food expires, and a static shortest path can lead into a trap. The heuristic does not solve a full search over future snake configurations and is not guaranteed to win. Assisted rounds are permanently marked practice. This is educational pathfinding, not machine learning.

Exercises: trace BFS layer by layer on a 5×5 grid; reconstruct a route using parent indices; compare a portal shortcut to a normal route; explain why BFS is not a guarantee of survival. Run [PathfindingTests.cpp](../Tests/PathfindingTests.cpp) for examples.
