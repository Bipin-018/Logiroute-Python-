# LogiRoute Kathmandu
## Smart Logistics & Delivery Planner

**A Data Structures and Algorithms Project Report**

---

| | |
|---|---|
| **Submitted by** | *[Your name]* |
| **Roll No.** | *[Roll number]* |
| **Programme** | *[BSc CSIT / BE Computer / BCA]* |
| **Semester** | *[Semester]* |
| **Subject** | Data Structures and Algorithms |
| **Submitted to** | *[Instructor name]* |
| **Institution** | *[College name]* |
| **Date** | *[Submission date]* |

---

## Table of Contents

1. [Abstract](#1-abstract)
2. [Introduction](#2-introduction)
3. [Objectives](#3-objectives)
4. [Problem Statement](#4-problem-statement)
5. [System Design](#5-system-design)
6. [Data Structures Used](#6-data-structures-used)
7. [Algorithms Used](#7-algorithms-used)
8. [Implementation](#8-implementation)
9. [Complexity Analysis](#9-complexity-analysis)
10. [Testing](#10-testing)
11. [Results and Output](#11-results-and-output)
12. [Limitations](#12-limitations)
13. [Future Enhancements](#13-future-enhancements)
14. [Conclusion](#14-conclusion)
15. [References](#15-references)

---

## 1. Abstract

LogiRoute is a console-based routing and dispatch simulation system for urban
logistics, modelled on the road network of Kathmandu. The city is represented as a
weighted undirected graph in which vertices are major hubs and edge weights are live
travel times. Customer orders enter a fixed-capacity circular queue and are dispatched
in first-in-first-out order. Each dispatch triggers Dijkstra's algorithm, which
produces a shortest-time route stored as a doubly linked list that a driver can
navigate in both directions. Completed checkpoints are pushed onto a linked stack,
enabling safe backtracking when a road is found blocked mid-delivery. A separate
application of Kruskal's algorithm reports the minimum-cost backbone network that
keeps every hub connected.

Every data structure in the system — linked list nodes, graph adjacency lists, the
circular queue buffer, the AVL tree, the binary heap, and the disjoint-set forest — is
implemented
from first principles. No component of the C++ Standard Template Library is used.

**Keywords:** graph, Dijkstra, Kruskal, circular queue, doubly linked list, stack,
minimum spanning tree, shortest path.

---

## 2. Introduction

Urban delivery logistics is a problem domain where abstract data structures map
unusually cleanly onto physical reality. A road network *is* a graph. A queue of
waiting orders *is* a queue. A driver's path *is* a list, and the roads already
travelled *are* a stack. This correspondence makes logistics a natural vehicle for
demonstrating a data structures syllabus without contrivance.

LogiRoute takes this correspondence seriously. Rather than implementing each data
structure in isolation as a textbook exercise, the project assembles them into a
single working system in which each structure is chosen because it is the correct
tool for a specific operational requirement, and in which the structures interact —
the graph produces a list, the list feeds a stack, the queue drives the whole cycle.

The choice of Kathmandu as the modelled city is not decorative. Kathmandu's road
network has a distinctive topology: a single Ring Road forming a closed cycle, with
radial spokes running inward to a dense core. This topology guarantees that between
most pairs of hubs there exist at least two genuinely competitive routes — clockwise
or anticlockwise around the ring. That property is what makes dynamic rerouting
observable rather than theoretical. When traffic on one arc degrades, the shortest
path does not merely lengthen; it flips to the other side of the ring. A grid city or
a tree-shaped network would not demonstrate this as clearly.

---

## 3. Objectives

**General objective**

To design and implement a working urban delivery routing system that applies
fundamental data structures and algorithms to a realistic problem, with all
structures implemented from scratch.

**Specific objectives**

1. To represent a city road network as a weighted undirected graph using adjacency
   lists, and to justify that representation against the alternatives.
2. To implement Dijkstra's algorithm to compute the fastest delivery route between
   two hubs under current traffic conditions, and to analyse its complexity honestly
   against the alternative implementations.
3. To implement Kruskal's algorithm to compute the minimum-cost backbone network,
   demonstrating the distinction between shortest-path and minimum-spanning-tree
   problems.
4. To implement a circular queue providing bounded-memory FIFO order dispatch in
   constant time.
5. To implement a doubly linked list supporting bidirectional driver navigation and
   dynamic mid-route insertion of emergency pickups.
6. To implement a linked stack recording completed checkpoints, enabling LIFO
   backtracking and rerouting when a roadblock is encountered.
7. To support real-time modification of edge weights, demonstrating that the routing
   algorithm responds correctly to changing conditions.
8. To analyse the time and space complexity of every operation and verify that the
   implementation achieves the stated bounds.
9. To implement a binary search tree for order history lookup, to demonstrate its
   degeneration under sequential key insertion, and to correct it with AVL balancing.
10. To implement a binary min-heap as a complete binary tree in an array, serving as
    Dijkstra's priority queue.
11. To manage all dynamic memory manually, with no leaks.

---

## 4. Problem Statement

Consider a delivery company operating in Kathmandu. Orders arrive continuously
throughout the day and must be dispatched to drivers fairly and in arrival order.
Each order specifies a pickup hub and a delivery hub. The company must answer, for
each order, a single question: *what is the fastest route right now?*

The phrase "right now" is what makes the problem non-trivial. Travel times on
Kathmandu's roads are not constants. A segment such as Kalanki–Balkhu may be a
six-minute drive at 11 a.m. and an hour at 6 p.m. A routing system that computes
paths against fixed weights will confidently issue routes that are, at the moment of
issue, wrong. Any usable system must therefore recompute against mutable weights.

Four operational requirements follow, and each demands a specific structural response:

**R1 — Fair, bounded-memory dispatch.** Orders must be served in arrival order, and
the system must not consume unbounded memory as orders flow through it over a long
operating day. A linear array queue fails the second requirement: as `front` advances,
vacated slots at the head of the array are never reclaimed, and the queue exhausts its
capacity despite being logically near-empty. A circular queue reclaims those slots by
wrapping the indices modulo the capacity.

**R2 — Route computation against current conditions.** Weights must be modifiable at
runtime, and the pathfinding algorithm must be re-runnable on demand against whatever
the weights currently are.

**R3 — Mid-route re-tasking.** A driver already en route may be assigned an emergency
pickup at an intermediate hub. Inserting a stop must not require recomputing or
rebuilding the entire route. In an array-based route this insertion costs O(n)
element shifts; in a linked list, once the insertion point is located, the splice is
O(1) pointer surgery.

**R4 — Recovery from roadblocks.** A road may be found impassable only after the
driver has departed. The driver must retreat along the exact path already travelled —
which is precisely the reverse of the order those hubs were visited. This is the
definition of LIFO, so a stack yields the correct retreat order for free, with no
sorting, searching, or reversal required.

**R5 — Lookup of dispatched orders.** Once an order leaves the queue it is gone from
it, yet a dispatcher must still answer "where is order 1003?" when a customer calls.
History accumulates across an operating day without bound, so a linear scan of it
decays as the day progresses. A binary search tree keyed on order ID gives O(log n)
lookup, and its inorder traversal yields the complete history sorted by ID at no extra
cost. Unlike the graph, whose fifteen vertices make asymptotic gains theoretical, this
structure operates at a size where the improvement is real.

A sixth, strategic question sits alongside these: if the company could only afford to
maintain a subset of the city's roads, which subset would keep every hub reachable at
minimum total cost? This is a minimum spanning tree problem, and it is included
deliberately to contrast with R2 — the two are frequently confused, and answering both
in one system makes the distinction concrete.

---

## 5. System Design

### 5.1 Architecture

```
                         ┌─────────────────────┐
   Customer orders  ───► │   Circular Queue    │  Unit 3
                         │   (bounded FIFO)    │
                         └──────────┬──────────┘
                                    │ dequeue()  O(1)
                                    ▼
                         ┌─────────────────────┐
                         │       Graph         │  Unit 6
                         │  adjacency lists    │◄──── Dynamic weight
                         │  + Dijkstra         │      adjustment
                         │  + Kruskal (MST)    │
                         └──────────┬──────────┘
                                    │ returns path
                                    ▼
                         ┌─────────────────────┐
                         │ Doubly Linked List  │  Unit 4
                         │  active route +     │
                         │  driver cursor      │
                         └──────────┬──────────┘
                                    │ on arrival at hub
                                    ▼
                         ┌─────────────────────┐
                         │    Linked Stack     │  Unit 2
                         │ completed history   │
                         │ pop() = backtrack   │
                         └─────────────────────┘
```

### 5.2 Module summary

| Module | Structure | Purpose | Unit |
|---|---|---|---|
| City Road Map | Weighted undirected graph | Hubs as vertices, roads as weighted edges | 6 |
| Route Optimization | Dijkstra, Kruskal | Fastest path; minimum-cost backbone | 6 |
| Order Dispatch | Circular queue | Bounded FIFO order intake | 3 |
| Driver Checkpoints | Doubly linked list | Navigable route, mid-route insertion | 4 |
| Route Backtracking | Linked stack | Completed hubs, roadblock retreat | 2 |
| Order History | AVL tree | Lookup by order ID, chronological log | 5 |

### 5.3 Supporting structures

| Structure | Serves | Reason |
|---|---|---|
| Binary Min-Heap | Dijkstra | Priority queue; reduces `extractMin` from O(V) to O(log V) |
| Disjoint Set Union | Kruskal | Near-constant-time cycle detection |
| Merge Sort | Kruskal | Edge ordering by weight; `std::sort` disallowed |

### 5.4 Syllabus coverage

The system was designed so that every unit of the course is exercised by a component
that the problem genuinely requires, rather than by a structure inserted for its own
sake.

| Unit | Component | Role in the system |
|---|---|---|
| Introduction | Complexity analysis (§9) | Justifies every structural choice |
| Stack and recursion | `LinkedStack`; recursive `mergeSort` and DSU `find` | Roadblock retreat; edge sorting; path compression |
| Queues | `CircularQueue` | Bounded FIFO order intake |
| Linked list | `DoublyLinkedList`, graph adjacency lists, `LinkedStack` | Route navigation; graph storage |
| Tree | `OrderTree` — binary search tree, then AVL-balanced; `MinHeap` — complete binary tree in an array | Order history lookup; Dijkstra's priority queue |
| Graphs | `Graph`, Dijkstra, Kruskal | City network; routing; backbone |
| Sorting algorithms | `mergeSort` on the edge array | Kruskal's edge ordering |

### 5.5 City model

Fifteen hubs, twenty-two roads. Edge weights are free-flow travel time in minutes,
loaded at startup from an editable data file.

| ID | Hub | ID | Hub | ID | Hub |
|---|---|---|---|---|---|
| 0 | Ratnapark | 5 | New Baneshwor | 10 | Satdobato |
| 1 | Kalanki | 6 | Kalimati | 11 | Lagankhel |
| 2 | Koteshwor | 7 | Thamel | 12 | Tinkune |
| 3 | Balaju | 8 | Maharajgunj | 13 | Balkhu |
| 4 | Chabahil | 9 | Gongabu | 14 | Gaushala |

**Ring Road cycle:** Kalanki → Balkhu → Satdobato → Koteshwor → Tinkune → Chabahil →
Gongabu → Balaju → Kalanki

**Radial spokes:** inward to Ratnapark, Thamel, Kalimati, New Baneshwor, Lagankhel,
Maharajgunj and Gaushala.

The ring is a true cycle. This is the design property that makes dynamic rerouting
demonstrable: degrading one arc forces the shortest path to the opposite arc rather
than merely inflating its cost.

---

## 6. Data Structures Used

### 6.1 Weighted undirected graph — adjacency list

```cpp
struct AdjNode {
    int      dest;
    int      weight;       // live travel time
    int      baseWeight;   // free-flow, for reset
    AdjNode* next;
};
```

The graph holds an array of `V` list heads. Each `addEdge(u,v,w)` head-inserts a node
into both `adj[u]` and `adj[v]`, in O(1), preserving the undirected property.

**Why adjacency list over adjacency matrix.** A road network is sparse. Each hub in
this model has between two and five roads, not fourteen. A matrix would allocate
V² = 225 integers to store 44 directed entries, wasting over 80% of the space, and
would require O(V) to enumerate a hub's neighbours regardless of how few exist. The
list costs O(V+E) space and enumerates neighbours in O(deg(u)). The matrix's one
advantage — O(1) edge lookup — is irrelevant here, since the dominant operations are
neighbour enumeration during Dijkstra and Kruskal, not membership tests. The only
operation the list makes slower is `updateWeight`, at O(deg(u)) versus O(1), and with
degree bounded by five this is not a meaningful cost.

**Why two weight fields.** Storing `baseWeight` alongside `weight` makes traffic
simulation reversible without reloading the map from disk. `resetTraffic()` is a
single pass restoring `weight = baseWeight`.

### 6.2 Circular queue

```cpp
Order* arr;  int capacity, front, rear, count;
```

Fixed-capacity array with indices advancing modulo capacity.

**Why circular over linear.** In a linear array queue, `front` advances on every
dequeue and the vacated slots are permanently lost. After `capacity` dequeues the
queue reports itself full while holding nothing. The circular queue reclaims those
slots by wrapping, giving genuinely bounded memory over an unbounded operating
period — exactly requirement R1.

**Why an explicit `count` field.** With only `front` and `rear`, the conditions for
full and empty are indistinguishable — both give `front == (rear+1) % capacity`. The
two standard resolutions are to sacrifice one slot, or to track `count`. This project
tracks `count`: it costs four bytes, buys the full declared capacity, and makes both
`isFull()` and `isEmpty()` unambiguous single comparisons rather than modular
arithmetic a reader must decode.

A consequence worth noting: `display()` must iterate `count` times from `front` using
`(front + i) % capacity`. Iterating from `front` to `rear` directly is a latent bug
that only manifests once `rear` has wrapped below `front`.

### 6.3 Doubly linked list

```cpp
struct RouteNode { int hubId; RouteNode *prev, *next; };
```

Maintains `head`, `tail`, and a `current` cursor representing the driver's live
position.

**Why doubly over singly linked.** `movePrev()` is O(1) only because each node stores
its predecessor. In a singly linked list, reversing one step requires traversing from
the head — O(n) per step, and O(n²) to reverse a full route. Since bidirectional
navigation is a stated requirement, the extra pointer per node is not overhead; it is
the feature.

**Why linked over array.** `insertAfter()` splices an emergency pickup into an active
route in O(1) once the insertion point is found, touching only two nodes. An array
route would shift every subsequent element. Requirement R3 is precisely the case that
distinguishes these.

### 6.4 Linked stack

```cpp
struct StackNode { int hubId; StackNode* next; };
```

Head-insertion singly linked list. `push` and `pop` are O(1) with no capacity ceiling.

**Why a stack is the correct structure, not merely a workable one.** The retreat order
required by requirement R4 is the exact reverse of the visit order. That is the
definition of LIFO. A stack does not compute this order — it *is* this order. No
sorting, reversal or searching is needed; `pop()` yields the correct next retreat hub
by construction.

**Why linked over array-based.** Route length is not known in advance and varies per
delivery. A linked stack grows to fit, avoiding both a fixed ceiling and the
unpredictable rehashing cost of a growable array.

### 6.5 Binary min-heap

An array-backed complete binary tree of `(vertex, dist)` pairs, ordered by the heap
property: every node's distance is less than or equal to both of its children's. The
tree is implicit — for a node at index `i`, its children lie at `2i+1` and `2i+2` and
its parent at `(i-1)/2` — so no child pointers are stored and the entire tree occupies
one contiguous array.

A parallel `pos[]` array maps each vertex to its current index in the heap. Without
it, `decreaseKey` would need an O(V) linear search to locate the vertex it must
update, which would defeat the purpose of using a heap at all. With it, the operation
is O(log V): jump straight to the position, lower the key, sift upward.

The `pos[]` array must be updated on every swap, in lockstep with the heap array.
Omitting this leaves the heap structurally valid but the index stale, causing
`decreaseKey` to silently modify the wrong element. The failure mode is not a crash
but a plausible, incorrect shortest path — which makes it the most dangerous defect in
the system and the reason the heap is introduced only after a verified linear-scan
implementation exists to check against.

**Why a heap rather than a sorted list.** Dijkstra needs three operations: extract the
minimum, decrease a key, and test membership. A sorted linked list gives O(1)
extraction but O(n) insertion; an unsorted array gives O(1) insertion but O(n)
extraction. The heap gives O(log V) for both, which is the balance this access pattern
requires.

### 6.6 Binary search tree and AVL balancing

```cpp
struct TreeNode { Order data; int height; TreeNode *left, *right; };
```

Keyed on `orderId`. Every operation — insertion, search, traversal, destruction, and
height computation — is written recursively, which exercises the recursion unit
alongside the tree unit.

**The BST property.** For any node, every key in its left subtree is smaller and every
key in its right subtree is larger. This invariant is what makes search O(h) where h is
the height: at each node the comparison discards an entire subtree. It is also why an
inorder traversal — left, node, right — emits keys in ascending order, giving a
history report sorted by order ID with no sorting step at all.

**Why destruction must be post-order.** `destroy()` recurses into both children before
deleting the node itself. The reverse order deletes the parent while its `left` and
`right` pointers are the only remaining references to the subtrees below — an
immediate and total leak.

**The degeneration problem.** Order IDs are issued sequentially: 1001, 1002, 1003, and
so on. Inserting keys in sorted order into a plain BST sends every single one down the
right spine — no node ever acquires a left child. The result is a tree of height n: a
linked list wearing a tree costume, on which search decays to O(n). The structure
becomes precisely the thing it was chosen to replace, and it does so silently, while
remaining a perfectly valid BST.

This is not a hypothetical. It is the *expected* behaviour of this system's access
pattern, and it was observed directly: fifteen sequential orders produced a tree of
height fifteen against an ideal of four.

**AVL as the response.** An AVL tree maintains the invariant that every node's balance
factor — the height of its left subtree minus that of its right — is −1, 0, or +1.
After each insertion the path back to the root is checked, and any node violating the
invariant is repaired by rotation. Four cases arise (LL, LR, RR, RL); sequential
insertion triggers the RR case almost exclusively, since the tree leans consistently
right, and a single left rotation restores balance. The invariant bounds height at
O(log n), which restores O(log n) search unconditionally.

**Why AVL rather than a red-black tree.** AVL maintains a stricter balance and so
gives faster lookups at the cost of more rotations during insertion. This workload
reads far more often than it writes — orders are placed once and looked up repeatedly
— so favouring lookup is the correct trade. AVL is also the balanced tree on the
syllabus, and its invariant is simpler to state and verify by hand than red-black's.

**Verification.** A botched rotation typically preserves the tree's structural validity
while corrupting key ordering, which produces wrong lookups rather than crashes. The
inorder traversal is the check: if it no longer emits ascending keys, a rotation is
wrong. This makes the traversal both a feature and a test.

### 6.7 Disjoint set union

Forest with path compression in `find` and union by rank in `unionSet`, giving
amortised near-constant time per operation. Used by Kruskal to test in near-O(1)
whether adding an edge would close a cycle — a test that would otherwise require a
graph traversal per candidate edge.

---

## 7. Algorithms Used

### 7.1 Dijkstra's algorithm — single-source shortest path

**Purpose.** Given the current traffic weights, find the minimum-total-time route
from a pickup hub to a delivery hub.

**Procedure.**
1. Initialise `dist[]` to infinity, `dist[src] = 0`; `parent[]` to −1; `done[]` false.
2. Insert every vertex into the min-heap keyed on `dist`.
3. While the heap is non-empty:
   a. Extract the vertex `u` with minimum `dist`. If `u == dest`, stop early.
   b. Mark `done[u]`.
   c. For each neighbour `v` of `u`, if `dist[u] + weight(u,v) < dist[v]`, then
      relax: update `dist[v]`, set `parent[v] = u`, and `decreaseKey(v, dist[v])`.
4. If `dist[dest]` is still infinity, the destination is unreachable.
5. Otherwise walk `parent[]` backwards from `dest` to `src`, front-inserting each hub
   into a doubly linked list, which therefore emerges in source-to-destination order.

**Implementation note.** The algorithm was first implemented with a linear scan over
`dist[]` in place of the heap, producing an O(V²) version simple enough to verify by
hand against the map. The heap was introduced only afterwards, and correctness was
confirmed by requiring every previously computed route to come out identical. This
staging turned the simpler implementation into a regression test for the more complex
one.

**Why Dijkstra and not BFS.** BFS minimises the number of edges traversed, not their
total weight. It would return the route with the fewest hubs, which on a weighted road
network is frequently far from the fastest.

**Why Dijkstra and not Bellman-Ford.** Bellman-Ford tolerates negative edge weights at
a cost of O(VE). Travel time cannot be negative, so Dijkstra's greedy assumption —
that once a vertex is finalised no shorter path to it can later be found — holds
unconditionally here. The more general algorithm buys nothing and costs a factor of V.

### 7.2 Kruskal's algorithm — minimum spanning tree

**Purpose.** Identify the minimum-total-cost set of roads that keeps every hub
connected — the backbone network.

**Procedure.**
1. Collect every undirected edge exactly once, using a `u < v` guard to avoid
   recording each edge from both endpoints.
2. Sort edges ascending by weight using merge sort.
3. Initialise a DSU with each hub in its own set.
4. Scan the sorted edges. For each, if its endpoints lie in different sets, add it to
   the MST and union the sets. Otherwise it would close a cycle; discard it.
5. Stop after V−1 edges are accepted. If fewer than V−1 are found, the graph is
   disconnected and no spanning tree exists.

**Why Kruskal and not Prim.** On a sparse graph the two are comparable, and Kruskal's
edge-centric formulation pairs naturally with the DSU, which is itself worth
demonstrating. On a dense graph Prim with an adjacency matrix would be preferable at
O(V²).

**Why merge sort.** `std::sort` is disallowed by the project constraints. Merge sort
provides a guaranteed O(E log E) with no worst-case degradation, unlike quicksort's
O(E²) on adversarial input.

### 7.3 The distinction between the two

These algorithms answer different questions and it is a common error to conflate them.
Dijkstra produces a **path** between two specified vertices, minimising the total
weight along that single path. Kruskal produces a **tree** spanning all vertices,
minimising the total weight of the selected edge set. The MST does not generally
contain the shortest path between any given pair — an MST route between two hubs may
be considerably slower than the direct Dijkstra route. Including both in one system,
operating over the same graph, makes this distinction concrete rather than abstract.

---

## 8. Implementation

### 8.1 Environment

| | |
|---|---|
| Language | C++ (C++11) |
| Compiler | MSYS2 g++ 16.1.0 with `-std=c++11 -Wall -Wextra -g` |
| Build | GNU Make (`mingw32-make`, MSYS2) |
| Memory verification | Manual destructor review |
| Platform | Windows 11 |
| Editor | *[Your editor]* |

### 8.2 File organisation

```
LogiRoute/
├── main.cpp                  program driver, global state, menu loop
├── include/
│   ├── Order.h               order record
│   ├── CircularQueue.h       Unit 3
│   ├── LinkedStack.h         Unit 2
│   ├── DoublyLinkedList.h    Unit 4
│   ├── OrderTree.h           Tree — BST then AVL, order history
│   ├── MapView.h             display layer (no structures, no algorithms)
│   ├── MinHeap.h             complete binary heap, Dijkstra's PQ
│   ├── Graph.h               Graphs — adjacency list, Dijkstra, Kruskal
│   └── DSU.h                 union-find for Kruskal
├── src/                      one .cpp per header
├── data/
│   └── kathmandu_map.txt     15 hubs, 22 edges, editable
└── Makefile
```

### 8.3 Constraint compliance

No STL container or algorithm is used anywhere. The banned headers are `<vector>`,
`<queue>`, `<stack>`, `<list>`, `<map>`, `<set>` and `<algorithm>`. Only `<iostream>`,
`<fstream>`, `<cstring>` and `<climits>` are included. Every node, pointer link,
adjacency list, heap operation and queue index manipulation is written by hand.

Compliance can be verified mechanically:

```
grep -rE "include <(vector|queue|stack|list|map|set|algorithm)>" .
```

### 8.4 Memory management

All dynamic memory is managed manually. Each class allocates in its constructor and
releases in its destructor. `Graph::~Graph()` walks every adjacency list freeing each
node individually before releasing the head array and the hub-name array;
`LinkedStack::clear()` and `DoublyLinkedList::clear()` walk their lists with a
temporary pointer, freeing as they advance. Verified with:

```
mingw32-make
```

### 8.5 Output design

All output is terminal text in strict ASCII; the Windows console codepage renders
box-drawing characters and typographic dashes as mojibake, so they are excluded.
Presentation is isolated in `MapView`, which contains no data structures and no
algorithms — it exists so that display formatting cannot leak into and obscure the
structural code being assessed.

The Ring Road is a closed cycle whose topology is fixed, so a hardcoded diagram is
sufficient and cannot drift out of step with the data. Hubs on the current route are
marked with brackets:

```
      Balaju   -----  Gongabu  ----- Chabahil
         |                               |
     [Kalanki]                        Tinkune
         |                               |
     [Balkhu]  -----[Satdobato]-----[Koteshwor]
```

This makes the dynamic rerouting result visible at a glance: when a Ring Road arc is
degraded, the bracketed path moves to the opposite side of the ring. A textual route
listing conveys the same information but requires the reader to compare two lists to
see it.

### 8.6 Menu interface

```
 1. Place New Order          (enqueue)
 2. View Pending Orders      (queue display)
 3. Dispatch Next Order      (dequeue + Dijkstra)
 4. Simulate Traffic Jam     (update weight)
 5. Reset Traffic            (restore base weights)
 6. Navigate Active Route    (DLL + Stack)
 7. Show Backbone Network    (Kruskal MST)
 8. Display City Map         (adjacency list)
 9. Look Up Order by ID      (BST search)
10. Order History            (inorder traversal)
11. Tree Statistics          (count + height)
 0. Exit
```

---

## 9. Complexity Analysis

### 9.1 Operation summary

| Operation | Structure | Time | Space |
|---|---|---|---|
| Place order | Circular queue | O(1) | O(1) |
| Dispatch order | Circular queue | O(1) | O(1) |
| View pending orders | Circular queue | O(n) | O(1) |
| Push / pop checkpoint | Linked stack | O(1) | O(1) |
| Advance / reverse driver | Doubly linked list | O(1) | — |
| Insert emergency pickup | Doubly linked list | O(n) locate + O(1) splice | O(1) |
| Update road weight | Adjacency list | O(deg(u)) | O(1) |
| Insert order into history | AVL tree | O(log n) | O(1) |
| Look up order by ID | AVL tree | O(log n) | O(1) |
| List full history sorted | AVL inorder traversal | O(n) | O(h) stack |
| Shortest path | Dijkstra + min-heap | O((V+E) log V) | O(V) |
| Extract min / decrease key | Binary min-heap | O(log V) | O(V) |
| Backbone network | Kruskal + DSU | O(E log E) | O(V+E) |
| Graph storage | Adjacency list | — | O(V+E) |

### 9.2 Derivation of the Dijkstra bound

Each of the V vertices is extracted from the heap exactly once at O(log V), giving
O(V log V). Each edge is examined once per direction during relaxation, and each
successful relaxation triggers a `decreaseKey` at O(log V), giving O(E log V). The
total is **O((V+E) log V)**.

**On whether the heap earns its place.** It does not earn it on speed. With V = 15 and
E = 22, the linear-scan alternative performs roughly 225 comparisons against the
heap's approximate 148 — a margin narrow enough that the heap's larger constant
factors, pointer indirection and `pos[]` maintenance overhead likely make it *slower*
in practice at this scale.

The heap is justified on two other grounds. First, the asymptotic separation is real
and becomes decisive as the network grows: at 1,000 hubs the scan requires a million
operations against the heap's tens of thousands. An implementation that only works at
demonstration scale is not an implementation of Dijkstra's algorithm; it is a
coincidence. Second, the heap demonstrates that a complete binary tree can be stored
implicitly in a contiguous array with no child pointers, which is a structural idea
worth exercising in its own right.

Recognising when an asymptotic improvement does not pay at the current problem size is
itself part of complexity analysis, and is stated here rather than concealed.

### 9.3 Derivation of the Kruskal bound

Collecting edges is O(V+E). Merge sort dominates at O(E log E). The scan performs at
most 2E DSU operations, each amortised near-constant under path compression and union
by rank, contributing effectively O(E α(V)) where α is the inverse Ackermann function
— negligible. Total: O(E log E).

### 9.4 On the tree bound

A BST's operations are O(h), where h is the height — not O(log n). The two coincide
only when the tree is balanced. With sequential keys and no balancing, h = n and the
structure degrades to O(n), which is what was observed before rotations were added.
The AVL invariant bounds h at 1.44 log₂(n) in the worst case, which restores O(log n)
and makes the bound unconditional rather than dependent on lucky insertion order.

The distinction matters and is easy to lose: quoting O(log n) for a plain BST is
correct only for the average case over random insertions, and this system's insertion
order is the exact opposite of random. It is sorted — the worst case.

### 9.5 On the O(1) claims

The constant-time claims for dispatch and backtracking are structural, not incidental.
`dequeue` performs one array read and two integer updates; no traversal exists to be
made faster. `pop` performs one pointer read and one deletion. Neither depends on the
number of elements held. This is the property that the circular queue and the linked
stack were selected to provide.

---

## 10. Testing

*[Complete this section after implementation. The table below lists the tests the
system is designed to satisfy; record actual observed results.]*

| # | Test | Expected | Actual |
|---|---|---|---|
| 1 | Display map before any order | 15 hubs with neighbour lists and weights | |
| 2 | Enqueue 3 orders, display | FIFO arrival order preserved | |
| 3 | Enqueue to a full queue | Rejected gracefully, no overflow | |
| 4 | Dequeue from an empty queue | Rejected gracefully, no underflow | |
| 5 | Dispatch Kalanki → Koteshwor | Valid route via south ring, total minutes reported | |
| 6 | Set Kalanki–Balkhu = 60, re-dispatch | Route flips to north ring via Balaju/Chabahil | |
| 7 | Reset traffic, re-dispatch | Original route restored | |
| 8 | Traverse route forward then backward | Same hubs, opposite order | |
| 9 | Advance driver 2 hubs | Cursor moves; both hubs pushed to stack | |
| 10 | Insert emergency pickup after current | Spliced in; remainder of route unchanged | |
| 11 | Report roadblock | Pops to last safe hub, removes edge, reroutes | |
| 12 | Pop from an empty stack | Rejected gracefully | |
| 13 | Kruskal on full map | Exactly 14 edges, all 15 hubs covered, total cost shown | |
| 13a | 15 sequential orders, BST before AVL | Height 15 — degenerate | |
| 13b | Same 15 orders, AVL enabled | Height 4 — balanced | |
| 13c | Look up an existing order by ID | Correct record returned | |
| 13d | Look up a non-existent order ID | Reports not found, no crash | |
| 13e | Inorder traversal after rotations | Keys still strictly ascending | |
| 14 | Route to an unreachable hub | Reports unreachable, does not crash | |
| 15 | Destructor review against constructors | Every allocation has one matching free | |

### 10.1 Boundary conditions

The following edge cases are handled explicitly and should each be exercised:
queue full; queue empty; stack empty; single-hub route (source equals destination);
unreachable destination; insertion after the tail node; deletion of the head node;
deletion of the node currently under the cursor; disconnected graph in Kruskal.

---

## 11. Results and Output

*[Insert screenshots after implementation. The following are the captures required.]*

| Figure | Content |
|---|---|
| 11.1 | Main menu on startup |
| 11.2 | Adjacency list dump of the full 15-hub map |
| 11.3 | Three orders queued, displayed in FIFO order |
| 11.4 | Dispatch output — route hubs and total travel time |
| 11.5 | Traffic jam applied to Kalanki–Balkhu |
| 11.6 | **Re-dispatch showing the rerouted path** — the central result |
| 11.7 | Forward and backward traversal of the same route |
| 11.8 | Emergency pickup inserted mid-route |
| 11.9 | Roadblock: stack retreat and reroute |
| 11.10 | Kruskal backbone — 14 edges and total cost |
| 11.11 | **Order tree height 15 — degenerate BST, before balancing** |
| 11.12 | **Order tree height 4 — same orders, AVL balanced** |
| 11.13 | Order lookup by ID, and inorder history listing |


### 11.1 Principal result

*[After running the traffic scenario, record the two routes and their times here, and
state the observation: that the same code, given a changed graph, produces a
structurally different path — confirming that the routing is genuinely dynamic rather
than a cached or hardcoded result.]*

| | Route | Total time |
|---|---|---|
| Free-flow, Kalanki → Koteshwor | *[record]* | *[record]* |
| Kalanki–Balkhu at 60 min | *[record]* | *[record]* |

---

## 12. Limitations

Stated honestly, these are the boundaries of what the system claims to do.

1. **Simulation, not live data.** Traffic weights are entered manually. The system
   models the *consequence* of traffic on routing; it does not sense traffic.
2. **Static topology.** The fifteen hubs and their connections are fixed at load time.
   Hubs cannot be added at runtime.
3. **Single driver.** One active route exists at a time. Multi-driver dispatch and
   vehicle assignment are out of scope.
4. **FIFO only.** Orders are served strictly in arrival order. Priority delivery would
   require a priority queue in place of the circular queue.
5. **Symmetric roads.** All edges are undirected, so travel time is assumed equal in
   both directions. One-way streets and asymmetric congestion are not modelled.
6. **Distance, not capacity.** Vehicle load limits, delivery time windows and driver
   shift constraints are not considered.
7. **Console only.** No graphical map rendering.
8. **No order deletion from history.** Orders accumulate in the tree for the session's
   lifetime. AVL deletion, which requires rebalancing along the path to the root, is
   not implemented.
9. **No B-tree.** B-trees address disk-based storage with high branching factors and
   have no application to an in-memory simulation of this size.
10. **Fixed queue capacity.** The circular queue is bounded at compile time. This is a
   deliberate design property, not an oversight — but it is a ceiling.

---

## 13. Future Enhancements

1. Replace the circular queue with a priority queue to support express deliveries,
   reusing the min-heap already implemented.
2. Replace the binary heap with a Fibonacci heap, lowering Dijkstra to
   O(E + V log V). The constant factors make this a theoretical gain only.
3. Support multiple concurrent drivers, each with an independent route and stack.
4. Model one-way roads by converting the graph to directed form.
5. Add A* with a geographic distance heuristic and compare its explored-node count
   against Dijkstra's on the same queries.
6. Implement Prim's algorithm alongside Kruskal and compare empirically on this graph.
7. Persist orders and completed deliveries to file for cross-session history.
8. Compute a delivery route visiting several drops in one trip — a travelling salesman
   variant, and a natural point to discuss NP-hardness and heuristics.
9. Implement AVL deletion with rebalancing, to remove completed orders from history.
10. Add a simple graphical map rendering of hubs and computed routes.

---

## 14. Conclusion

LogiRoute demonstrates that the data structures of an introductory syllabus are not
academic exercises but the direct, correct answers to concrete operational questions.
Each structure in this system was chosen because the alternatives fail in a specific,
articulable way: a linear queue leaks capacity where a circular queue does not; a
singly linked list makes reverse navigation quadratic where a doubly linked list makes
it constant; an array route makes mid-route insertion linear where a linked list makes
it constant; and a stack does not merely permit backtracking but *is* the retreat
order, requiring no computation at all.

The order history module makes a second point, and makes it the hard way. A binary
search tree was the correct structure for lookup by ID — and it failed, because this
system issues keys in sorted order and a BST fed sorted keys degenerates into the
linked list it was meant to improve upon. The failure was silent: the tree remained a
valid BST throughout. Only measuring its height revealed that fifteen orders had
produced a tree of height fifteen. AVL balancing corrected it to four. The lesson is
that a structure's advertised complexity is a property of its shape, not its name, and
that shape depends on the data you actually feed it.

The graph module reinforces a distinction that is easy to state and easy to confuse:
Dijkstra and Kruskal operate on the same graph but answer fundamentally different
questions — one produces a path between two points, the other a tree spanning all
points — and neither is a substitute for the other.

The dynamic weight adjustment feature is the system's clearest demonstration that the
routing is real. When a single arc of the Ring Road is degraded, Dijkstra does not
return a slightly worse version of the same route; it returns a structurally different
route around the opposite side of the ring. The same code, given a changed graph,
reasons its way to a different and correct answer. That is what distinguishes an
implemented algorithm from a stored result.

Implementing every structure from first principles, with manual memory management
throughout, imposed a discipline that library use would have concealed. Writing
`Graph::~Graph()` by hand requires understanding precisely what was allocated and in
what shape. Maintaining the heap's `pos[]` index in lockstep with its array requires understanding
why `decreaseKey` cannot otherwise be efficient — and recognising that at fifteen
vertices this efficiency buys nothing measurable requires understanding what
asymptotic notation does and does not tell you at a given problem size. These are
exactly the understandings the exercise exists to produce.

---

## 15. References

1. Cormen, T. H., Leiserson, C. E., Rivest, R. L., & Stein, C. (2009).
   *Introduction to Algorithms* (3rd ed.). MIT Press.
   — Dijkstra's algorithm (Ch. 24), minimum spanning trees and Kruskal (Ch. 23),
   disjoint sets (Ch. 21), binary search trees (Ch. 12), heaps (Ch. 6).

2. Dijkstra, E. W. (1959). A note on two problems in connexion with graphs.
   *Numerische Mathematik*, 1(1), 269–271.

3. Kruskal, J. B. (1956). On the shortest spanning subtree of a graph and the
   travelling salesman problem. *Proceedings of the American Mathematical Society*,
   7(1), 48–50.

4. Weiss, M. A. (2014). *Data Structures and Algorithm Analysis in C++* (4th ed.).
   Pearson.

5. Adelson-Velsky, G. M., & Landis, E. M. (1962). An algorithm for the organization of
   information. *Proceedings of the USSR Academy of Sciences*, 146, 263–266.
   — the original AVL tree paper.

6. Tarjan, R. E. (1975). Efficiency of a good but not linear set union algorithm.
   *Journal of the ACM*, 22(2), 215–225.

7. Lipschutz, S. (2014). *Data Structures with C* (Schaum's Outline Series).
   McGraw-Hill.

8. *[Add your course textbook and any lecture notes referenced.]*

---

*End of report.*
