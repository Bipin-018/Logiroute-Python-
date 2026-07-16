# CLAUDE.md — LogiRoute Kathmandu

Read this fully before writing any code.

---

## What this is

A console-based delivery routing simulator for Kathmandu. Data Structures &
Algorithms coursework. A city road network is a weighted undirected graph. Orders
queue FIFO, get dispatched, and each dispatch runs Dijkstra to produce a route the
driver navigates.

**This is a student's coursework.** It is graded on correct, readable, hand-written
data structures — not on architecture. Judge every decision by "can a second-year
student defend this in a 10-minute viva," not "is this good production code."

---

## Environment — read carefully

**Windows 11. MSYS2 g++ 16.1.0. PowerShell 5.1.**

- Build with **`mingw32-make`**. Plain `make` is NOT installed. Do not use it.
- The binary is **`logiroute.exe`**. Run with `./logiroute`.
- **PowerShell 5.1 does not support `&&`.** Never chain commands with it.
  Issue every command on its own line.
- **Valgrind does not exist on Windows.** Never suggest it. Verify memory
  correctness by reading destructors against constructors instead.
- Paths use backslashes in the shell, forward slashes in C++ source. Both fine.
- **Keep all string literals pure ASCII.** No em-dashes, arrows, or box-drawing
  characters in anything passed to `cout` — the Windows console codepage renders them
  as mojibake. Comments may contain them; output must not.

---

## Hard rules

1. **No STL containers.** Banned: `<vector>` `<queue>` `<stack>` `<list>` `<map>`
   `<set>` `<algorithm>`. No `std::sort`, no `std::priority_queue`.
   Allowed: `<iostream>` `<fstream>` `<cstring>` `<climits>`.
   Raw arrays, raw pointers, `new`/`delete` only.
2. **C++11.** `g++ -std=c++11 -Wall -Wextra -g -Iinclude`. Zero warnings.
3. **Do not edit `include/*.h`.** The interfaces are settled. Fill in `src/*.cpp`
   stubs. If a signature is genuinely wrong, say so — don't silently change it.
   **`src/MapView.cpp` and `src/Order.cpp` are already COMPLETE. Do not touch them.**
   MapView is presentation only — fixed-layout printf, no data structures. Call its
   functions; don't reimplement or "improve" them.
4. **Every `new` gets a `delete`.** Write each destructor when you write the class.
5. **Two structures are staged deliberately.**
   - Dijkstra: linear scan in Stage 2, MinHeap in Stage 10. Never both at once.
   - OrderTree: plain BST in Stage 8, AVL rotations in Stage 9. **The Stage 8
     degenerate tree is not a bug — it is the demo.** Do not "fix" it early.

---

## Keep it simple — read this twice

The instinct to make this "better" will make it worse for its purpose.

**Do NOT:**
- Use templates. `CircularQueue` holds `Order`. `LinkedStack` holds `int`. Done.
- Add smart pointers, RAII wrappers, move semantics, or `const` correctness beyond
  what the headers already declare.
- Add exception handling. Return `bool` for failure, as the stubs already do.
- Add new files, classes, helpers, or utility headers.
- Add logging, config, colours, ASCII art, or progress bars.
- Write clever one-liners. Write the obvious loop.
- Refactor code that already passes its check.

**DO:**
- Write plain, boring, commented code a student could read aloud to an examiner.
- **Use MapView for anything visual.** `drawHeading(title)` for section headers,
  `drawRule(n)` for horizontal rules, `drawRouteChain(...)` for routes,
  `drawRingMap(...)` for the Ring Road diagram. Don't hand-roll output formatting
  when a MapView call exists — that's how output drifts into looking like debug spew.
- Plain `cout` elsewhere. Aligned columns via `setw` or padded `printf`.
- Comment the *why* on tricky pointer steps, not the *what*.
- Use exactly the function names the headers declare.

If unsure whether something is too complex: it is. Do the simpler thing.

---

## Current state

The project **compiles and runs right now**. Menu handlers print `[TODO]`.
It must still compile and run after every stage. Never leave it broken.

Every empty function already has its algorithm written out as comments inside it.
Follow those comments — they are correct.

---

## Build order

Do **one stage at a time**. After each: run `mingw32-make`, confirm zero warnings,
run the stated check, then **stop and report**. Do not skip ahead. Do not combine
stages.

### Stage 1 — Graph basics
`src/Graph.cpp`: `addEdge`, `display`, `setHubName`, `hubName`, `findHubByName`,
`edgeWeight`, `~Graph`
`main.cpp`: `displayCityMap()`, plus the hardcoded 5-hub fallback where the TODO sits.

- `addEdge` is undirected — head-insert into **both** `adj[u]` and `adj[v]`.
- Write `~Graph` **now**. Walk every list freeing each node, then the names, then both
  arrays. Most likely viva question in the project.

**Check:** option 8 prints an adjacency list for 5 hubs, then the ring diagram below
it. Read `~Graph` back and confirm every allocation is freed.

### Stage 2 — Dijkstra
`src/Graph.cpp`: `dijkstra`

- **Linear scan for the minimum.** Loop over `dist[]`, pick the smallest not-yet-done
  vertex. `include/MinHeap.h` exists but is NOT used yet — Stage 10 swaps it in.
  Correctness first, complexity later.
- Arrays: `int* dist`, `int* parent`, `bool* done`. `new` them, `delete[]` them.
- Reconstruct by walking `parent[]` from dest back to src.
- Return `nullptr` if unreachable. Set `totalTime` by reference.

**Check:** call it temporarily from `main`, print hubs and total minutes for two
hardcoded hubs. Verify by hand against the 5-hub map.

### Stage 3 — DoublyLinkedList
`src/DoublyLinkedList.cpp`: all 11 stubs (`contains` included — MapView needs it to
highlight route hubs).
Then have `dijkstra` build and return a real list via `insertAtFront`.

- `insertAfter` is the emergency pickup. Rewire the new node's `prev`/`next` **before**
  overwriting `target->next`. Handle the tail case.
- `clear()` — walk with a temp pointer. Never delete then dereference.

**Check:** `traverseForward()` and `traverseBackward()` print the same hubs in
opposite order. Confirm `clear()` frees every node.

### Stage 4 — Orders and dispatch — MILESTONE
`src/CircularQueue.cpp`: all 4 stubs.
`main.cpp`: `placeOrder`, `viewPendingOrders`, `dispatchNextOrder`, `readHub`.

- `display()` must iterate `count` times using `(front + i) % capacity`. Iterating
  `front..rear` breaks once `rear` wraps below `front`.
- `dispatchNextOrder`: dequeue → `dijkstra` → store in `activeRoute` → `resetCursor`
  → clear stack → `history->updateStatus(id, STATUS_IN_TRANSIT)` → then display:
  `drawRouteChain(*city, *activeRoute, mins)` followed by
  `drawRingMap(*city, activeRoute)`. Set `onDelivery = true`.
- `readHub` accepts a hub name or an id; re-prompt on bad input.

**Check:** place 3 orders, view in FIFO order, dispatch one, see a real route.
First genuinely demoable point. **Report and pause here.**

### Stage 5 — Full map + traffic
`main.cpp`: `loadMap`, `simulateTrafficJam`, `resetTraffic` handler.
`src/Graph.cpp`: `updateWeight`, `resetTraffic`.
Delete the hardcoded 5-hub fallback once loading works.

- Parse `data/kathmandu_map.txt`: `HUBS n`, then n × `id name`; `EDGES m`, then
  m × `u v w`. Skip blanks and `#` lines.
- `updateWeight` must update **both** directions or the graph silently becomes
  directed. Leave `baseWeight` untouched so reset works.

**Check:** dispatch Kalanki → Koteshwor, note the route. Set Kalanki–Balkhu to 60.
Dispatch again — route must flip to the other side of the Ring Road. Reset, dispatch,
original returns. **This is the demo centrepiece.**

### Stage 6 — Stack and navigation
`src/LinkedStack.cpp`: all 5 stubs.
`src/Graph.cpp`: `removeEdge`.
`main.cpp`: `navigateRoute`, `advanceDriver`, `handleRoadblock`.

- `navigateRoute` is a small sub-menu: advance / reverse / show route / insert pickup
  / report roadblock / finish delivery.
- `advanceDriver`: `moveNext()`, push the cleared hub onto `cleared`.
- `handleRoadblock`: pop to the last safe hub, `removeEdge` the blocked road, re-run
  `dijkstra` from there to `activeOrder.destHub`, replace `activeRoute`.
  **Delete the old route list before reassigning.**

**Check:** advance twice, insert a pickup, report a roadblock, watch it retreat and
reroute. Confirm the old route was deleted.

### Stage 7 — Kruskal
`src/DSU.cpp`: `find`, `unionSet`.
`src/Graph.cpp`: `collectEdges`, `merge`, `mergeSort`, `kruskalMST`.
`main.cpp`: `showBackboneNetwork`.

- `collectEdges`: the `if (u < p->dest)` guard stops each undirected edge being
  recorded twice.
- `mergeSort` on `Edge[]` by weight. Write it yourself — `std::sort` is banned.
- If `taken < V-1` the graph is disconnected — print that, don't print a wrong MST.

**Check:** option 7 prints 14 edges and a total cost. No hub missing.

### Stage 8 — Order history BST (Tree unit)
`src/OrderTree.cpp`: the Stage 8 section only — `insert`, `insertNode`, `find`,
`findNode`, `updateStatus`, `displayInorder`, `inorder`, `destroy`, `subtreeHeight`,
`height`, `displayStats`.
`main.cpp`: `lookUpOrder`, `showOrderHistory`, `showTreeStats`. Also call
`history->insert(o)` in `placeOrder`, and `history->updateStatus(...)` in
`dispatchNextOrder` (IN_TRANSIT) and on delivery completion (DELIVERED).

**Plain BST only. Do NOT write the AVL section yet.** Leave those stubs empty.

- All helpers are recursive. That's deliberate — it covers the recursion unit.
- `destroy` must be POST-order: children before parent. Delete the parent first and
  the child pointers are gone.
- `inorder` on a BST emits keys ascending, so history prints sorted with no sort step.

**Check — this one matters.** Place 15 orders (IDs 1001..1015 sequentially), then hit
option 11. **Height must be 15, not 4.** The tree has degenerated into a linked list:
sequential keys always insert right, so there is no branching. This is correct
behaviour for Stage 8 and it is the entire reason Stage 9 exists.
**Screenshot this.** Tell the user to keep it for the report.

### Stage 9 — AVL balancing (Tree unit)
`src/OrderTree.cpp`: the Stage 9 section — `nodeHeight`, `updateHeight`,
`balanceFactor`, `rotateRight`, `rotateLeft`, `rebalance`.
Then add two lines to `insertNode`: `updateHeight(node); return rebalance(node);`

- `nodeHeight` is the null-safe accessor. Never read `node->height` directly anywhere.
- In `rotateRight(y)`: update `y`'s height BEFORE `x`'s. `x` is the new root and its
  height depends on `y`'s.
- `rotateLeft` is the exact mirror. Swap every left/right.
- Sequential IDs hit the RR case on nearly every insert.

**Check — the demo.** Same 15 sequential orders, option 11 again. **Height must now be
4.** Same input, same code path, one number changed from 15 to 4. Also confirm option
9 (lookup) and option 10 (inorder) still return correct results — a botched rotation
silently corrupts ordering, and inorder is how you catch it. If inorder is no longer
ascending, a rotation is wrong.
**Screenshot this too.** The 15-vs-4 contrast is the balanced-binary-tree unit.

### Stage 10 — MinHeap
`src/MinHeap.cpp`: all 7 stubs.
`src/Graph.cpp`: uncomment the MinHeap include, replace the linear scan in `dijkstra`.

Swaps Dijkstra's linear scan for a heap, lowering it to O((V+E) log V).

**This stage is droppable.** It is an optimisation, not a syllabus unit — the tree
unit is covered by Stages 8-9. If time is short or it fights back, revert to the
linear scan, tell the user, and change the report's complexity table to O(V²).
A working O(V²) beats a broken O((V+E) log V). Never risk a unit for an optimisation.

- `swapItems` **must** update `pos[]` for both vertices as well as swapping `arr[]`.
  Forgetting this leaves the heap valid but the index stale, so `decreaseKey` silently
  edits the wrong element. The failure mode is a wrong route, not a crash. This is the
  single most dangerous bug in the project.
- `pos[v] == -1` means v is not in the heap.
- Replace step 2a of `dijkstra`: `extractMin()` instead of the scan, and call
  `decreaseKey(v, dist[v])` after each successful relaxation.

**Check:** every route Dijkstra produced in Stage 5 must be *identical* after the
swap. Same hubs, same total minutes. If any route changed, the heap is wrong —
that's the `pos[]` bug. Re-run the Kalanki–Balkhu traffic test both ways.

### Stage 11 — Polish
- Tidy output alignment. Bad menu input must not crash or infinite-loop.
- Re-read every destructor; confirm each allocation has a matching free.
- Confirm no banned header:
  `grep -rE "include <(vector|queue|stack|list|map|set|algorithm)>" .`

---

## Reporting

After each stage state: which stage, which functions you wrote, that it compiles with
zero warnings, the result of the check, and anything you were unsure about. Then
stop and wait.

Do not silently deviate. If something here is wrong or impossible, say so rather than
quietly working around it.
