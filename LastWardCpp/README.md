# THE LAST WARD (C++ edition)

Top-down horror game, ported from Python to C++17 and rebuilt around the data structures and
algorithms from the DSA course. The game logic uses **no STL containers**: every list, stack, queue,
heap, tree and graph comes from `dsa/` and was written from scratch.

## Build

The game needs raylib 5.x. Everything else (`dsa_demo`, tests) needs only a C++17 compiler.

**Visual Studio 2022 (easiest on Windows)**
1. Install vcpkg, then `vcpkg install raylib:x64-windows` and `vcpkg integrate install`.
2. File > Open > Folder... > this folder (it contains CMakeLists.txt). Pick target `lastward`, run.
   (Without vcpkg, CMake downloads raylib itself on first configure; needs git + internet.)

**VS Code / command line**
```
cmake -S . -B build
cmake --build build --config Release
```
Then run **from this folder** so `assets/` is found:
`build/lastward` (Windows MSVC: `build\Release\lastward.exe`).

Optional: put `menu_music.mp3` and `game_music.mp3` next to the exe / in this folder (the same
files used by the Python version). Without them a built-in drone plays. Sound effects are synthesised.

**Quick check without graphics:** `dsa_demo` prints a tour of every structure; `ctest` runs the tests.

Controls: WASD move, H hide/leave closet, R restart, F3 monster-brain panel,
F4 toggle debug, F5 data-structure panel, ESC quit.

## Concept map (lecture -> where it is used)

| Lecture topic | Code | Used in the game for |
|---|---|---|
| Complexity, Big-O, benchmarking | `dsa/sorting.hpp` `runSortBenchmark` | F5 panel / demo timing table |
| Recursion (factorial, fib, gcd, sum) | `dsa/recursion.hpp` | demo, call counts; DFS and tree traversals are recursive |
| Arrays / dynamic array | `dsa/dynarray.hpp` | everywhere (tile lists, rooms) |
| Singly linked list (insert/delete/sorted insert) | `dsa/lists.hpp` `LinkedList` | key inventory, event log |
| Doubly linked list | `dsa/lists.hpp` `DoublyLinkedList` | player route history (read backward) |
| Stack ADT (array + linked) | `dsa/stack_queue.hpp` | bracket check, postfix evaluation, path reporting, browser history |
| Queue ADT (circular + linked) | `dsa/stack_queue.hpp` | BFS, sound-event queue, patrol plan |
| Deque | `dsa/stack_queue.hpp` `Deque` | monster's last-4-rooms memory, recent run scores |
| Binary heap, heapify, comparators | `dsa/heap.hpp` | priority queue for closet search, Dijkstra, Huffman |
| Priority queue (heap vs sorted list), SJF, triage | `heap.hpp`, `dsa/scenarios.hpp` | closet search; demo/tests |
| Expression trees, infix->postfix, bracket matching | `dsa/expr.hpp` | live monster tuning formulas, e.g. `(122 + 7 * keys) * aggr` |
| Binary trees: properties, strict/complete/balanced | `dsa/trees.hpp` `BST` | tests/demo |
| BST (insert, find, delete 3 cases, 4 traversals) | `dsa/trees.hpp` | leaderboard, hiding-habit counts |
| Duplicates via BST | `findDuplicates` | tests/demo |
| Decision tree | `dsa/trees.hpp` `DecisionTree` | monster picks patrol/chase/search/etc each frame |
| General tree (first-child/next-sibling) | `dsa/trees.hpp` `GeneralTree` | Hospital > wing > room > closet/key |
| Graphs: list/matrix, degree, density | `dsa/graph.hpp` | tile graph, places graph |
| BFS (with predecessor/dist) | `Graph::bfs` | patrol and search paths |
| DFS recursive + iterative, components | `Graph::dfs*`, `components` | level validation (all keys reachable) |
| Dijkstra | `Graph::dijkstra` | chase pathing, interception feasibility |
| Topological sort | `Graph::topoSort` | objectives DAG |
| Minimum spanning tree (Prim) | `Graph::prim` | corridor network report (F5) |
| Huffman coding | `dsa/huffman.hpp` | compresses `monster_brain.lwb` save |
| Sorting (selection...heap sort), searching | `dsa/sorting.hpp` | benchmark; binary search in tests |

Items covered only in the demo/tests (not in live gameplay): array-stack overflow behaviour,
heap-sort variants, recursion exercises, sorted-list priority queue, SJF/OS scheduling, tree-shape predicates.

## Layout
`dsa/` the library | `game/` logic (core, level, brain, game, audio_synth, diagnostics) | `main.cpp` raylib front end |
`tests/` | `assets/` sprite sheets
