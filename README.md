# LogiRoute Kathmandu

Console-based delivery routing simulator. DSA coursework, C++11, no STL containers.

---

## Build

**Windows 11 + MSYS2** (this project's platform):

```
mingw32-make
./logiroute
```

`mingw32-make`, not `make`. The binary is `logiroute.exe`.
PowerShell 5.1 has no `&&` — run commands on separate lines.

Missing `mingw32-make`? `pacman -S mingw-w64-ucrt-x86_64-make`

The skeleton compiles and runs as-is. Menu handlers print `[TODO]` until implemented.

---

## Files

```
LogiRoute/
├── CLAUDE.md              build instructions for Claude Code
├── README.md              this file
├── REPORT.md              the submission report
├── Makefile
├── main.cpp               globals + menu loop DONE; 12 handlers are stubs
├── include/               all 9 headers DONE — don't edit
│   ├── Order.h
│   ├── CircularQueue.h    Queues
│   ├── LinkedStack.h      Stack and recursion
│   ├── DoublyLinkedList.h Linked list
│   ├── OrderTree.h        Tree — BST then AVL, order history
│   ├── MapView.h          display only — COMPLETE, don't edit
│   ├── MinHeap.h          Dijkstra's priority queue
│   ├── Graph.h            Graphs
│   └── DSU.h              union-find for Kruskal
├── src/                   Order.cpp + MapView.cpp DONE; other 7 are stubs
└── data/
    └── kathmandu_map.txt  15 hubs, 22 edges — nothing reads it until Stage 5
```

Dijkstra is built in two passes: linear scan first (Stage 2, correctness), then the
MinHeap swapped in (Stage 9, complexity). See "Design notes".

---

## Status

**Done:** all 9 headers, `src/Order.cpp`, `src/MapView.cpp` (all display code),
`main.cpp` menu loop, Makefile, map data.

**To write:** 73 functions, ~1000 lines. Every stub has the algorithm written out as
comments inside it. Budget: 3 weeks, solo.

| File | Stubs | Difficulty |
|---|---|---|
| `src/DSU.cpp` | 2 | Easy |
| `src/OrderTree.cpp` | 17 | Medium (BST) → Hard (AVL rotations) |
| `src/MinHeap.cpp` | 7 | Hard — `pos[]` bookkeeping |
| `src/CircularQueue.cpp` | 4 | Easy |
| `src/LinkedStack.cpp` | 5 | Easy |
| `src/DoublyLinkedList.cpp` | 10 | Medium |
| `src/Graph.cpp` | 13 | Hard |
| `main.cpp` handlers | 12 | Medium |

---

## Build order

Do these in sequence. Each ends in something demonstrable. Details in `CLAUDE.md`.

1. Graph basics — `addEdge`, `display`, `~Graph`
2. Dijkstra — linear scan
3. DoublyLinkedList
4. **CircularQueue + dispatch** ← first real milestone
5. Full map loading + traffic simulation
6. LinkedStack + roadblock recovery
7. Kruskal + DSU + merge sort
8. **Order history BST** — watch it degenerate to height 15
9. **AVL rotations** — same input, height drops to 4
10. MinHeap — swap into Dijkstra (droppable)
11. Polish

---

## Constraints

**Banned:** `<vector>` `<queue>` `<stack>` `<list>` `<map>` `<set>` `<algorithm>`
**Allowed:** `<iostream>` `<fstream>` `<cstring>` `<climits>`

Verify: `grep -rE "include <(vector|queue|stack|list|map|set|algorithm)>" .`

Every `new` needs a `delete`. Write each destructor as you write the class.
Valgrind doesn't exist on Windows — review destructors by hand instead.

---

## Syllabus coverage

| Unit | Covered by |
|---|---|
| Introduction | Complexity analysis — REPORT §9 |
| Stack and recursion | `LinkedStack`; recursion in `mergeSort` and DSU `find` |
| Queues | `CircularQueue` |
| Linked list | `DoublyLinkedList`, adjacency lists, `LinkedStack` |
| **Tree** | **`OrderTree` — BST, then AVL balanced.** Plus `MinHeap` (complete binary tree, array-backed) |
| Graphs | `Graph`, Dijkstra, Kruskal |
| Sorting algorithms | `mergeSort` on the edge list |

Full syllabus. Nothing uncovered.

## Output

Terminal, pure ASCII (the Windows console mangles box-drawing characters and
em-dashes). All display code lives in `src/MapView.cpp`, which is already written —
it contains no data structures and no algorithms, so it isn't worth your time.

Dispatch prints the route as a chain, then lights it up on the Ring Road:

```
    Kalanki --6--> Balkhu --8--> Satdobato --12--> Koteshwor

    Total: 26 min across 4 hubs

      Balaju   -----  Gongabu  ----- Chabahil
         |                               |
     [Kalanki]                        Tinkune
         |                               |
     [Balkhu]  -----[Satdobato]-----[Koteshwor]

    [ ] = on route      (Ring Road; spokes not shown)
```

Jam Kalanki-Balkhu to 60 and re-dispatch: the brackets jump to the top of the ring.
The rerouting becomes something you can see in one screenshot rather than something
the examiner has to read two lists to believe.

## Design notes

**Why the BST degenerates on purpose.** Order IDs run 1001, 1002, 1003... Sequential
keys always insert right, so a plain BST never branches — height 15 on 15 orders, a
linked list wearing a tree costume, lookup back to O(n). Stage 8 builds exactly that
and you screenshot it. Stage 9 adds rotations and the same 15 orders give height 4.
One number, 15 → 4, is the whole balanced-binary-tree unit.

Build the broken one first. A problem you caused and then fixed is worth far more in a
viva than an AVL presented because the syllabus asked for one.

**Why the MinHeap, honestly.** At V=15 it is not faster. Linear scan is O(V²)=225 ops;
the heap is O((V+E) log V)≈148 — close enough that the heap's constant factors and
pointer indirection likely make it *slower* in practice. It's in the project because the asymptotic argument becomes decisive as V grows, and
because an implicit array-backed complete binary tree is worth exercising. It is NOT
carrying the tree unit — `OrderTree` does that — so it's the one stage you can cut if
week 3 turns ugly. Both facts are worth saying out loud in a viva; the examiner is more
impressed by knowing when an optimisation doesn't pay than by reciting that it does.

**Why linear scan first.** Stage 2 gets Dijkstra correct with a scan you can verify by
hand. Stage 9 swaps in the heap and every route must come out identical. If a route
changes, the heap is wrong — that's a free regression test you'd never get by writing
the heap first.

**Why the Ring Road matters.** Kathmandu's ring is a true cycle, so most hub pairs
have two competitive routes. Degrading one arc flips the shortest path to the other
side rather than just inflating its cost. That's what makes the traffic demo real.
