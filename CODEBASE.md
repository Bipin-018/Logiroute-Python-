# LogiRoute Kathmandu — Codebase Documentation

This document explains what the code contains and how it works, file by file
and function by function, as the code exists today. It does not explain why
any structure was chosen (see REPORT.md) and does not cover building or
running the program (see README.md).

---

## 1. File Map

| File | Contents |
|---|---|
| `Makefile` | Build rules (`g++ -std=c++11 -Wall -Wextra -g -Iinclude`); not detailed here — see README.md. |
| `main.cpp` | Program entry point, global object instances, menu loop, all 12 menu-handler functions, map-file loader, shared input helpers. |
| `include/Order.h` | `Order` struct declaration, status constants, `statusName()` declaration. |
| `src/Order.cpp` | `Order` constructors, `statusName()` definition. |
| `include/CircularQueue.h` | `CircularQueue` class declaration — bounded FIFO array of `Order`. |
| `src/CircularQueue.cpp` | `CircularQueue` method definitions. |
| `include/LinkedStack.h` | `StackNode` struct, `LinkedStack` class declaration — unbounded singly-linked LIFO of `int` hub ids. |
| `src/LinkedStack.cpp` | `LinkedStack` method definitions. |
| `include/DoublyLinkedList.h` | `RouteNode` struct, `DoublyLinkedList` class declaration — doubly-linked route with a driver cursor. |
| `src/DoublyLinkedList.cpp` | `DoublyLinkedList` method definitions. |
| `include/OrderTree.h` | `TreeNode` struct, `OrderTree` class declaration — BST/AVL order history keyed on `orderId`. |
| `src/OrderTree.cpp` | `OrderTree` method definitions: plain BST operations plus AVL rotation machinery. |
| `include/MinHeap.h` | `HeapItem` struct, `MinHeap` class declaration — array-backed binary min-heap with a vertex→index map. |
| `src/MinHeap.cpp` | `MinHeap` method definitions. |
| `include/DSU.h` | `DSU` class declaration — disjoint-set union for Kruskal's cycle detection. |
| `src/DSU.cpp` | `DSU` method definitions (`find` with path compression, `unionSet` with union-by-rank). |
| `include/Graph.h` | `AdjNode` struct, `Edge` struct, `Graph` class declaration — weighted undirected adjacency-list graph. |
| `src/Graph.cpp` | `Graph` method definitions: adjacency-list mutation, Dijkstra's shortest path, Kruskal's MST. |
| `include/MapView.h` | Free-function declarations for console output formatting. |
| `src/MapView.cpp` | `MapView` function definitions — Ring Road diagram, route chain, headings, rules. |
| `data/kathmandu_map.txt` | The hub/edge data file parsed by `main.cpp`'s `loadMap()`. Format documented in the `loadMap` entry below. |
| `README.md`, `REPORT.md`, `CLAUDE.md` | Build/run instructions, design rationale, and AI-assistant build instructions respectively — not covered here. |
| `*.o`, `logiroute.exe`, `nul` | Build artifacts, not source. |

---

## 2. Global State

All persistent program state lives as global variables at the top of `main.cpp`:

```cpp
const int  MAX_HUBS      = 15;
const int  QUEUE_CAPACITY = 20;

Graph*            city        = nullptr;
CircularQueue*    orderQueue  = nullptr;
OrderTree*        history     = nullptr;
DoublyLinkedList* activeRoute = nullptr;
LinkedStack*      cleared     = nullptr;
Order             activeOrder;
bool              onDelivery  = false;
int               nextOrderId = 1001;
```

- **`city`** (`Graph*`) — the road network. Created once in `main()` via `new Graph(MAX_HUBS)`, giving it a fixed 15 vertices regardless of how many hubs the data file actually defines. Populated by `loadMap()`. Read and mutated by nearly every menu handler. Destroyed once, in `cleanup()`.
- **`orderQueue`** (`CircularQueue*`) — the FIFO of orders awaiting dispatch. Created via `new CircularQueue(QUEUE_CAPACITY)` (capacity 20). Written to by `placeOrder()` (enqueue), read/emptied by `dispatchNextOrder()` (dequeue), displayed by `viewPendingOrders()`. Destroyed in `cleanup()`.
- **`history`** (`OrderTree*`) — every order ever placed, keyed by `orderId`, independent of whether it's still pending, in transit, or delivered. Created via `new OrderTree()`. Written to by `placeOrder()` (insert) and by `dispatchNextOrder()`/`navigateRoute()`'s finish-delivery case (status updates). Read by `lookUpOrder()`, `showOrderHistory()`, `showTreeStats()`. Destroyed in `cleanup()`.
- **`activeRoute`** (`DoublyLinkedList*`) — the route currently being driven, or `nullptr` if no delivery is in progress. Starts `nullptr`. First assigned by `dispatchNextOrder()`. Reassigned by `handleRoadblock()` when a reroute happens (the old list is explicitly `delete`d first in both places before the pointer is overwritten). Finally freed by `cleanup()`.
- **`cleared`** (`LinkedStack*`) — the trail of hubs already passed on the current delivery, most-recently-passed on top. Created once via `new LinkedStack()` and never reallocated; instead it is emptied with `cleared->clear()` at the start of every new dispatch. Pushed to by `advanceDriver()`, popped by `handleRoadblock()`. Destroyed in `cleanup()`.
- **`activeOrder`** (`Order`, by value, not a pointer) — a copy of the order currently on the road. Assigned in `dispatchNextOrder()`. Read by `handleRoadblock()` (for `destHub`) and by `navigateRoute()`'s finish-delivery case (for `orderId` and `destHub`). Has automatic storage duration as a global — no explicit construction/destruction needed since `Order` owns no dynamic memory.
- **`onDelivery`** (`bool`) — true exactly while a delivery is in progress. Set `true` at the end of a successful `dispatchNextOrder()`. Set `false` when `navigateRoute()`'s `'f'` (finish delivery) case runs. Checked by `navigateRoute()`'s entry guard.
- **`nextOrderId`** (`int`) — the id to assign to the next placed order. Starts at 1001. Incremented once per successful `placeOrder()` call. Never decremented or reused.

`main()` also declares two `const int` capacity constants (`MAX_HUBS`, `QUEUE_CAPACITY`) used only at the two `new Graph(...)`/`new CircularQueue(...)` construction sites and once more as the size of the fixed-size `Edge mst[MAX_HUBS]` local array inside `showBackboneNetwork()`.

---

## 3. Data Flow — One Order, End to End

This traces a single order from creation through delivery, naming every
function it passes through in call order.

**1. Placement (menu option 1).**
`main()`'s switch calls **`placeOrder()`**. It checks `orderQueue->isFull()`
(`CircularQueue::isFull`) first, before prompting for anything. It reads a
customer name into a bounded local buffer, then calls **`readHub()`** twice
(for source and destination). Each `readHub()` call internally calls
`Graph::vertexCount()`, `Graph::hubName()`, and `Graph::findHubByName()` to
validate whatever the user typed. `placeOrder()` then constructs
`Order o(nextOrderId, name, src, dst)` — this runs
**`Order::Order(int id, const char* name, int src, int dst)`**, which copies
the name via `strncpy` and sets `status = STATUS_PENDING`.

`placeOrder()` calls **`orderQueue->enqueue(o)`** (`CircularQueue::enqueue`),
which copies the whole `Order` struct by value into `arr[rear]`. On success,
it also calls **`history->insert(o)`** (`OrderTree::insert`), which calls the
private recursive **`insertNode(root, o)`**. This creates a *second*,
independent copy of the order's data as a new heap-allocated `TreeNode` — the
queue's copy and the tree's copy share no memory from this point on.
`insertNode` walks down the tree comparing `orderId`, allocates the new node
at the correct leaf position, and on the way back up the recursion calls
`updateHeight(node)` then `return rebalance(node);` — every insert can
trigger up to one AVL rotation (`rotateLeft`/`rotateRight`) to keep the tree
balanced. Finally `nextOrderId` is incremented and a confirmation is printed.

At this point the order exists in two places: one value-copy sitting in
`orderQueue`'s array, one value-copy wrapped in a `TreeNode` inside `history`.

**2. Dispatch (menu option 3).**
`main()` calls **`dispatchNextOrder()`**. It calls **`orderQueue->dequeue(o)`**
(`CircularQueue::dequeue`), which copies `arr[front]` out and advances
`front` — this is what guarantees FIFO order regardless of any earlier
wraparound. It then calls **`city->dijkstra(o.sourceHub, o.destHub, mins)`**
(`Graph::dijkstra`). Internally this allocates `dist[]`/`parent[]`/`done[]`,
builds a **`MinHeap`** seeded with all `V` vertices, and repeatedly calls
**`MinHeap::extractMin`**/**`MinHeap::decreaseKey`** to run the relaxation
loop until the destination is popped or the heap is exhausted. It reconstructs
the path by walking `parent[]` backwards from `dest` to `src`, calling
**`DoublyLinkedList::insertAtFront`** for each hub — this produces a brand
new `DoublyLinkedList` already in `src → dest` order. `dijkstra` returns
`nullptr` if the destination is unreachable.

If a route came back, `dispatchNextOrder()` copies `o` into the global
`activeOrder`, `delete`s any pre-existing `activeRoute`, assigns the new
route, calls **`activeRoute->resetCursor()`** (cursor starts at the source),
calls **`cleared->clear()`** (`LinkedStack::clear`, wiping any leftover
checkpoints from a previous delivery), sets `onDelivery = true`, and calls
**`history->updateStatus(o.orderId, STATUS_IN_TRANSIT)`**
(`OrderTree::updateStatus`), which calls the private **`findNode`** to locate
the *tree's* copy of this order by id and mutates its `status` field in
place — the queue's copy of the order is gone at this point (it was consumed
by `dequeue`), so only the tree's copy is ever updated hereafter. The result
is rendered via `MapView::drawRouteChain` and `MapView::drawRingMap`.

**3. Navigation (menu option 6).**
`main()` calls **`navigateRoute()`**, a nested single-character sub-menu loop.

- `'a'` (advance) calls **`advanceDriver()`**: reads the current hub via
  `activeRoute->currentHub()`, calls **`activeRoute->moveNext()`**
  (`DoublyLinkedList::moveNext`), and on success pushes the hub just left
  onto `cleared` via **`cleared->push()`** (`LinkedStack::push`) — so the
  stack always holds the trail behind the driver, most recent on top.
- `'e'` (roadblock) calls **`handleRoadblock()`**: reads the current hub,
  peeks the next hub on the route (a `moveNext`/`currentHub`/`movePrev`
  sequence that restores the cursor to where it started), calls
  **`city->removeEdge(current, next)`** (`Graph::removeEdge`) to delete that
  edge from both adjacency-list directions, pops `cleared` via
  **`cleared->pop()`** for a retreat hub (falling back to the driver's
  current position if the stack is empty), then calls
  **`city->dijkstra(retreatFrom, activeOrder.destHub, mins)`** a *second*,
  independent time, building a brand-new `DoublyLinkedList`. It then
  `delete`s the *old* `activeRoute` before assigning the new one — the
  explicit ordering that prevents a leak on reroute.
- `'f'` (finish) calls **`history->updateStatus(activeOrder.orderId,
  STATUS_DELIVERED)`** — the same tree node touched in step 2, now flipped
  to its final status — prints a completion message, and sets
  `onDelivery = false`.

**4. After delivery.**
The order's only surviving record is the `TreeNode` inside `history`, now
carrying `STATUS_DELIVERED`. It can be retrieved later via option 9
(`lookUpOrder` → `OrderTree::find` → `findNode`) or listed in full via
option 10 (`showOrderHistory` → `OrderTree::displayInorder` → `inorder`,
which walks the tree left-root-right, printing ascending by `orderId` with
no explicit sort step because that's what an inorder BST walk produces for
free).

---

## 4. Per-File Documentation

### `include/Order.h` / `src/Order.cpp`

**Purpose:** the plain-data order record shared by the queue and the tree,
plus status constants and a status-to-string helper.

**Constants:**
```cpp
const int STATUS_PENDING    = 0;
const int STATUS_IN_TRANSIT = 1;
const int STATUS_DELIVERED  = 2;
```

**Struct `Order`:**
- `int orderId;` — unique sequential id assigned by `main.cpp`'s `nextOrderId` counter.
- `char customer[50];` — null-terminated customer name, truncated to 49 characters plus terminator on construction.
- `int sourceHub;` — vertex index of the pickup hub.
- `int destHub;` — vertex index of the delivery hub.
- `int status;` — one of the three `STATUS_*` constants.

No invariant is enforced internally on `status` beyond what construction and
`updateStatus`'s callers pass in — there is no validation that a status value
is actually one of the three constants.

**Functions:**

- `Order::Order()`
  Default constructor. Sets `orderId=0`, `sourceHub=-1`, `destHub=-1`,
  `status=STATUS_PENDING`, and `customer[0]='\0'`. Used as a placeholder
  wherever an `Order` is needed before real data is available — e.g.
  `CircularQueue`'s backing array is `new Order[cap]`, which default-
  constructs every slot up front, and `dispatchNextOrder`'s local
  `Order o;` before `dequeue` overwrites it. O(1).

- `Order::Order(int id, const char* name, int src, int dst)`
  The real constructor used when placing an order. Sets `orderId`,
  `sourceHub`, `destHub`, and `status=STATUS_PENDING` via the initializer
  list, then `strncpy(customer, name, 49)` followed by an explicit
  `customer[49] = '\0'`. The explicit trailing terminator is necessary
  because `strncpy` does *not* null-terminate its destination if the source
  is 49 characters or longer. O(min(len(name), 49)).

- `const char* statusName(int status)`
  Maps a status constant to a display string via a `switch`: `"Pending"`,
  `"In transit"`, `"Delivered"`, or `"Unknown"` for any other value (a
  defensive default). O(1).

**Non-obvious detail:** `Order` has no destructor and no pointer members —
`customer` is a fixed-size embedded array — so copying an `Order` by value
(as both `CircularQueue` and `TreeNode` do) is a safe, ordinary memberwise
copy with no shared state. This is what allows the same logical order's data
to exist independently in the queue's array, the tree's node, and the global
`activeOrder`, all at once, with no aliasing concerns.

---

### `include/CircularQueue.h` / `src/CircularQueue.cpp`

**Purpose:** a bounded, array-backed FIFO queue of `Order` values with O(1)
enqueue/dequeue via index arithmetic.

**Class `CircularQueue` members:**
- `Order* arr;` — heap array of `capacity` slots, allocated once, never resized.
- `int capacity;` — fixed size set at construction (`main.cpp` passes 20).
- `int front;` — index of the oldest live element.
- `int rear;` — index of the newest live element; starts at `-1`.
- `int count;` — number of live elements.

**Invariant:** `count` alone determines empty (`count==0`) or full
(`count==capacity`) — `front` and `rear` are never compared directly to each
other to answer that question. This is what makes wraparound safe: after
enough enqueue/dequeue cycles, `rear` can be numerically *less* than `front`
(e.g. `front=15, rear=4` in a 20-slot queue), and the class still functions
correctly because nothing depends on their relative ordering, only on `count`.

**Functions:**

- `CircularQueue::CircularQueue(int cap = 20)`
  Initializer list: `arr(new Order[cap]), capacity(cap), front(0), rear(-1),
  count(0)`. `new Order[cap]` default-constructs every slot. O(cap) time and
  space.

- `CircularQueue::~CircularQueue()`
  `delete[] arr;` — one array, one matching free.

- `bool isEmpty() const` — `return count == 0;`. O(1).
- `bool isFull() const` — `return count == capacity;`. O(1).
- `int size() const` — `return count;`. O(1).

- `bool enqueue(const Order& o)`
  Inserts at the back. Returns `false` immediately, without mutating
  anything, if `isFull()`. Otherwise: `rear = (rear + 1) % capacity;` then
  `arr[rear] = o;` (value-copy assignment) then `++count;`, returns `true`.
  The modulo is what wraps `rear` from `capacity-1` back to `0`. O(1).

- `bool dequeue(Order& out)`
  Removes from the front. Returns `false` (leaving `out` untouched) if
  `isEmpty()`. Otherwise: `out = arr[front];` then
  `front = (front + 1) % capacity;` then `--count;`, returns `true`. O(1).

- `bool peek(Order& out) const`
  Non-destructive read of the front element: identical guard to `dequeue`,
  but never touches `front` or `count`. O(1). *Declared and implemented but
  not called anywhere in `main.cpp`.*

- `void display() const`
  If `count == 0`, prints `"(no pending orders)\n"` and returns. Otherwise
  prints a left-justified header row (`cout.setf(ios::left)`, then
  `cout.width(n)` immediately before each of `ID`(7), `Customer`(20),
  `Src`(5), `Dst`(5), followed by `Status`), then loops
  `for (int i = 0; i < count; ++i)` reading `arr[(front + i) % capacity]`
  and printing the same five fields with the same widths. O(count).

**Non-obvious detail (called out explicitly in the code's own comment):**
the display loop *must* iterate `count` times via `(front + i) % capacity`,
not walk from `front` to `rear` directly, because once the queue has wrapped
at least once, a naive `front`-to-`rear` walk would need extra logic to
detect the wraparound and stop correctly; iterating by `count` avoids that
entirely. `cout.width(n)` is re-issued before *every* field print in both the
header and each row, because `width()` only affects the single next
formatted `<<` operation and silently resets to 0 afterward.

---

### `include/LinkedStack.h` / `src/LinkedStack.cpp`

**Purpose:** an unbounded singly-linked LIFO stack of `int` hub ids,
recording the trail of hubs a driver has already passed.

**Struct `StackNode`:**
- `int hubId;` — the stored value.
- `StackNode* next;` — link toward the node below it.
- `StackNode(int id) : hubId(id), next(nullptr) {}` — always starts
  unlinked; the caller links it in.

**Class `LinkedStack` members:**
- `StackNode* topPtr;` — the top node, or `nullptr` if empty.
- `int count;` — number of nodes on the stack.

**Invariant:** `topPtr == nullptr` if and only if `count == 0`; walking
`topPtr->next` exactly `count` times reaches `nullptr`.

**Functions:**

- `LinkedStack::LinkedStack()` — `topPtr(nullptr), count(0)`. O(1).
- `LinkedStack::~LinkedStack()` — `{ clear(); }`, delegating to `clear()`.

- `bool isEmpty() const` — `return topPtr == nullptr;`. O(1).
- `int size() const` — `return count;`. O(1).

- `void push(int hubId)`
  `StackNode* n = new StackNode(hubId); n->next = topPtr; topPtr = n;
  ++count;` — classic head-insertion: the new node's `next` is wired to the
  *old* top before `topPtr` is overwritten, preserving the rest of the
  chain underneath it. O(1).

- `bool pop(int& out)`
  Returns `false` (leaving `out` untouched) if `isEmpty()`. Otherwise saves
  `topPtr` into a local `old`, reads `out = old->hubId`, advances
  `topPtr = old->next`, then `delete old; --count;`, returns `true`. `old`
  is saved *before* `topPtr` is reassigned specifically so there is still a
  valid pointer to free after `topPtr` has already moved on — deleting
  through `topPtr` after reassigning it would delete the new top instead of
  the one just popped. O(1).

- `bool top(int& out) const`
  Non-destructive peek at the top element, same empty-guard as `pop`. O(1).
  *Declared and implemented but not called anywhere in `main.cpp`.*

- `void display() const`
  If empty, prints `"(empty)\n"`. Otherwise walks `topPtr` to `nullptr`,
  printing each `hubId` joined by `" <- "` (top-to-bottom order). O(count).
  *Not called from any current menu handler in `main.cpp`* (it was used as
  a temporary debug hook during development, per the project's build
  history, and left in place as part of the class's public interface).

- `void clear()`
  Walks `topPtr`, saving `next` into a local before `delete`-ing the current
  node, advancing to the saved `next`; after the loop, sets `count = 0`.
  O(count). This is the function both `~LinkedStack()` and `main.cpp`'s
  `cleared->clear()` (at the start of every new dispatch) call.

**Non-obvious detail:** the same save-next-before-delete discipline appears
in both `pop()` (save-before-reassign) and `clear()` (save-before-delete),
because reading `p->next` *after* `delete p` is undefined behavior — the
memory may already be reclaimed.

---

### `include/DoublyLinkedList.h` / `src/DoublyLinkedList.cpp`

**Purpose:** a doubly-linked list of hub ids representing a route, with a
`current` cursor tracking the driver's live position.

**Struct `RouteNode`:**
- `int hubId;`
- `RouteNode* prev;`
- `RouteNode* next;`
- `RouteNode(int id) : hubId(id), prev(nullptr), next(nullptr) {}` — starts unlinked.

**Class `DoublyLinkedList` members:**
- `RouteNode* head;`
- `RouteNode* tail;`
- `RouteNode* current;` — the driver's cursor; `nullptr` until `resetCursor()` runs, or after `clear()`.
- `int count;`

**Invariant:** `head==nullptr` iff `tail==nullptr` iff `count==0`. When
non-empty, walking `head->next` exactly `count-1` times reaches `tail`, and
the reverse walk via `tail->prev` reaches `head` in the same number of
steps. `current`, when non-null, always points at a node reachable from
`head`.

**Functions:**

- `DoublyLinkedList::DoublyLinkedList()` — all four members zeroed/nulled. O(1).
- `DoublyLinkedList::~DoublyLinkedList()` — `{ clear(); }`.

- `bool isEmpty() const` — `return head == nullptr;`. O(1).
- `int size() const` — `return count;`. O(1).

- `bool contains(int hubId) const`
  Linear scan from `head` to `nullptr`, returns `true` on the first match.
  O(n). Used by `MapView`'s `slot()` helper to decide whether to bracket a
  hub as "on route" when drawing the ring diagram.

- `void insertAtEnd(int hubId)`
  Creates the node. If empty, `head = tail = n`. Otherwise
  `tail->next = n; n->prev = tail; tail = n;`. Increments `count`. O(1).
  *Not called anywhere in the current codebase* — `insertAtFront` is what
  `dijkstra` actually uses.

- `void insertAtFront(int hubId)`
  Mirror of `insertAtEnd`: if empty, `head = tail = n`; otherwise
  `n->next = head; head->prev = n; head = n;`. Increments `count`. O(1).
  This is the method `Graph::dijkstra` calls while walking `parent[]`
  *backwards* from `dest` to `src` — inserting each hub at the front as
  it's visited means the finished list ends up in forward `src → dest`
  order with no separate reversal pass.

- `bool insertAfter(int targetHub, int newHub)`
  Scans from `head` for a node with `hubId == targetHub`; returns `false`
  if the scan reaches `nullptr`. Otherwise creates `n`, sets `n->next =
  t->next; n->prev = t;` *first* — before touching `t->next` — because the
  next step needs `t->next`'s original value: if it's non-null,
  `t->next->prev = n` (only reachable while `t->next` still points at the
  original successor); if it's null (`t` was the tail), `tail = n` instead.
  Only then does `t->next = n;` finally rewire the predecessor. Increments
  `count`, returns `true`. O(n) for the scan, O(1) for the splice. This
  implements the "emergency pickup" feature in `navigateRoute`'s `'d'` case.

- `bool deleteNode(int hubId)`
  Scans for a match `p`; returns `false` if not found. Relinks around it:
  predecessor side — `p->prev->next = p->next` if `p` has a predecessor,
  else `head = p->next`; successor side — `p->next->prev = p->prev` if `p`
  has a successor, else `tail = p->prev`. If `current == p`, moves the
  cursor forward: `current = p->next` (which can leave `current` as
  `nullptr` if the deleted node was both `current` and the tail). Then
  `delete p; --count;`, returns `true`. O(n). *Not called from any menu
  handler in the current `main.cpp`.*

- `void resetCursor()` — `current = head;`. O(1). Called once per dispatch,
  right after a new route is built.

- `bool currentHub(int& out) const`
  `if (current == nullptr) return false; out = current->hubId; return
  true;`. O(1).

- `bool moveNext()`
  `if (current == nullptr || current->next == nullptr) return false;
  current = current->next; return true;`. Fails, leaving `current`
  unchanged, exactly at the tail or when the cursor is unset. O(1).

- `bool movePrev()`
  Mirror: fails at the head or when unset. O(1). This is the operation the
  doubly-linked structure exists to make O(1) — a singly-linked list could
  not support it without a full re-walk from `head`.

- `void traverseForward() const`
  Walks `head` to `nullptr` via `next`, printing each `hubId`; the node
  that is `current` (compared by pointer identity) is printed in
  `[brackets]`, others bare; consecutive hubs joined by `" -> "`. O(n).

- `void traverseBackward() const`
  Mirror, walking `tail` to `nullptr` via `prev`. O(n).

- `void clear()`
  Walks `head`, saving `next` before `delete`-ing the current node — same
  save-before-delete pattern as `LinkedStack::clear()` — then resets
  `head = tail = current = nullptr; count = 0;`. O(n).

- `const RouteNode* headNode() const { return head; }`
  Inline accessor, defined directly in the header. Exposes the raw head
  pointer for read-only external traversal. O(1) itself. Used by
  `MapView::drawRouteChain` (walks `node->next` directly to print the chain
  with per-edge weights) and by `navigateRoute`'s `'c'` (show route) case
  (walks it to sum edge weights along the current path).

**Non-obvious detail:** `contains()` and `headNode()` are the *only* two
ways external code reads into this class without going through the cursor.
Both exist because `MapView.cpp` contains no data structures of its own —
it borrows `DoublyLinkedList`'s internal node chain directly through
`headNode()`/`RouteNode::next` rather than duplicating any traversal logic.

---

### `include/OrderTree.h` / `src/OrderTree.cpp`

**Purpose:** a binary search tree keyed on `Order::orderId`, holding the
full order history, self-balanced via AVL rotations so that sequential ids
(1001, 1002, 1003, ...) do not degrade it into a linked list.

**Struct `TreeNode`:**
- `Order data;` — the order payload, stored by value (a full copy).
- `int height;` — cached height of the subtree rooted here (leaf = 1).
- `TreeNode* left;`
- `TreeNode* right;`
- `TreeNode(const Order& o) : data(o), height(1), left(nullptr), right(nullptr) {}` —
  starts as a leaf. A lone node's true height genuinely is 1, so this is
  correct at construction without any further work; `height` only needs
  active maintenance once children are attached.

**Class `OrderTree` members:**
- `TreeNode* root;`
- `int count;` — total number of `insert()` calls made (does not decrement;
  the tree never removes individual nodes, only frees everything on
  destruction).

**Invariants:**
- *BST:* for every node, every key in its left subtree is `<` its key,
  every key in its right subtree is `>` its key. Exact duplicates are
  rejected by `insertNode` (see below).
- *AVL:* for every node reachable from `root`, `|balanceFactor(node)| <= 1`
  after every `insert()` call, and `node->height` always equals
  `1 + max(nodeHeight(left), nodeHeight(right))`.

**Public functions:**

- `OrderTree::OrderTree()` — `root(nullptr), count(0)`. O(1).
- `OrderTree::~OrderTree()` — `{ destroy(root); }`.
- `int size() const` — `return count;`. O(1).

- `void insert(const Order& o)`
  `root = insertNode(root, o); ++count;`. O(log n) (the tree stays
  balanced). `count` is incremented unconditionally, even on the path where
  `insertNode` silently rejects a duplicate `orderId` — in practice this
  never happens, since `main.cpp` always generates fresh, strictly
  increasing ids.

- `bool find(int orderId, Order& out) const`
  Calls `findNode(root, orderId)`; returns `false` (out untouched) if not
  found, otherwise copies `n->data` into `out` and returns `true`.
  O(log n).

- `bool updateStatus(int orderId, int newStatus)`
  Calls `findNode(root, orderId)`; returns `false` if not found, otherwise
  mutates `n->data.status = newStatus` in place and returns `true`. This is
  why `findNode` returns a raw, non-const `TreeNode*` — the caller needs to
  write through it. O(log n).

- `void displayInorder() const`
  If `count == 0`, prints `"(no orders yet)\n"` and returns. Otherwise
  prints a left-justified header (`ID`(7), `Customer`(20), then `Status`)
  and calls `inorder(root)`. O(n).

- `void displayStats() const`
  Prints `"Total orders: "` + `count` and `"Tree height:  "` + `height()`,
  then computes the theoretical minimum ("ideal") height for `count` nodes
  by hand, without `<cmath>`: starting `idealHeight=0, cap=1`, loops
  `while (cap < count + 1) { cap *= 2; ++idealHeight; }`. This doubles `cap`
  until it exceeds `count`, and the number of doublings equals
  `ceil(log2(count+1))`. O(log n) for this loop, plus the O(n) cost of
  `height()`.

- `int height() const` — `return subtreeHeight(root);`. O(n) — a full
  recursive recomputation, *not* a cached O(1) read; only individual nodes'
  `height` fields are cached, not any tree-wide value.

**Private functions — Stage-8 group (plain BST):**

- `TreeNode* insertNode(TreeNode* node, const Order& o)`
  Recursive insert with an AVL finish. Base case:
  `if (node == nullptr) return new TreeNode(o);` — this is the only site in
  the entire program where a `TreeNode` is allocated. Otherwise compares
  `o.orderId` to `node->data.orderId`: strictly less recurses left
  (`node->left = insertNode(node->left, o)`), strictly greater recurses
  right, equal returns `node` unchanged immediately (the duplicate is
  silently discarded — no allocation, no height/rebalance work on that
  path). After a genuine recursive call returns, `updateHeight(node)`
  recomputes this node's height from its (possibly changed) children, then
  `return rebalance(node);` — which may return a *different* node (the
  result of a rotation) as this subtree's new root. Every caller up the
  recursion chain reassigns its own `left`/`right` to whatever this call
  returned, so a rotation performed deep in the tree correctly re-attaches
  above it. O(log n) (bounded by the AVL height invariant).

- `TreeNode* findNode(TreeNode* node, int orderId) const`
  `if (!node || node->data.orderId == orderId) return node;` — one line
  covers both "not found" (`nullptr` in, `nullptr` out) and "found" (the
  matching node returned); callers only ever check for null, never need to
  distinguish the two cases by any other means. Otherwise recurses left or
  right via the conditional operator. O(log n).

- `void inorder(TreeNode* node) const`
  `if (!node) return; inorder(node->left); <print>; inorder(node->right);`.
  Because keys strictly increase left-to-right in a BST, this visits nodes
  in strictly ascending `orderId` order with no explicit sort step. Print
  formatting matches `displayInorder`'s header widths. O(n).

- `void destroy(TreeNode* node)`
  `if (!node) return; destroy(node->left); destroy(node->right); delete node;` —
  **post-order**, deliberately: both children are fully destroyed *before*
  the parent is freed, because deleting the parent first would destroy the
  only pointers (`node->left`, `node->right`) needed to reach the children
  at all. A pre-order or in-order destroy would leak everything below
  whichever node is freed first. O(n).

- `int subtreeHeight(TreeNode* node) const`
  `if (!node) return 0; int l = subtreeHeight(left), r = subtreeHeight(right);
  return 1 + (l > r ? l : r);`. A from-scratch recursive height computation,
  independent of the cached `height` field — this is what the public
  `height()` calls. O(n).

**Private functions — Stage-9 group (AVL):**

- `int nodeHeight(TreeNode* node) const`
  `return node ? node->height : 0;` — the null-safe accessor. Every other
  AVL function below reads a child's height exclusively through this, so a
  missing child (a leaf's absent subtree) is treated as height 0 without
  every call site needing its own null check. O(1).

- `void updateHeight(TreeNode* node)`
  `int l = nodeHeight(node->left), r = nodeHeight(node->right);
  node->height = 1 + (l > r ? l : r);`. Recomputes *one* node's cached
  height from its two children's already-correct cached heights. O(1)
  itself — relies on the caller having already fixed up the children first.

- `int balanceFactor(TreeNode* node) const`
  `if (!node) return 0; return nodeHeight(node->left) - nodeHeight(node->right);`.
  Positive means left-heavy, negative means right-heavy. O(1).

- `TreeNode* rotateRight(TreeNode* y)`
  ```cpp
  TreeNode* x = y->left;
  TreeNode* B = x->right;
  x->right = y;
  y->left  = B;
  updateHeight(y);     // y first — it's now the CHILD
  updateHeight(x);
  return x;
  ```
  Saves `x` (y's left child) and `B` (x's right subtree) before either is
  overwritten. The rotation: `y` becomes `x`'s right child; `B` — the only
  subtree that has to move, since it sat "between" `x` and `y` in key order
  — becomes `y`'s new left child. `updateHeight(y)` **must** run before
  `updateHeight(x)`: `y` is now the child (its subtree just shrank) and `x`
  is the new subtree root whose height calculation reads
  `nodeHeight(x->right)`, i.e. `nodeHeight(y)` — computing `x`'s height
  first would read `y`'s *stale* pre-rotation value. O(1).

- `TreeNode* rotateLeft(TreeNode* x)`
  Exact mirror, every left/right swapped: `y = x->right; B = y->left;
  y->left = x; x->right = B; updateHeight(x); updateHeight(y); return y;`
  (`x`, now the child, updated first). O(1).

- `TreeNode* rebalance(TreeNode* node)`
  Computes `bf = balanceFactor(node)` and checks the four classic AVL cases:
  - **LL** (`bf > 1 && balanceFactor(node->left) >= 0`): `return
    rotateRight(node);`
  - **LR** (`bf > 1 && balanceFactor(node->left) < 0`): `node->left =
    rotateLeft(node->left); return rotateRight(node);`
  - **RR** (`bf < -1 && balanceFactor(node->right) <= 0`): `return
    rotateLeft(node);`
  - **RL** (`bf < -1 && balanceFactor(node->right) > 0`): `node->right =
    rotateRight(node->right); return rotateLeft(node);`
  - Otherwise: `return node;` unchanged.

  O(1) — at most two O(1) rotation calls. Because this program's order ids
  are always sequential, every real insert takes the **RR** path (the new
  key always goes right, the tree leans right, one left rotation restores
  balance); LL/LR/RL are present for general correctness but are not
  exercised by this program's actual insert pattern.

**Non-obvious detail:** `rotateRight`'s in-source ASCII-art comment uses a
literal `.` character where a backslash would visually belong, e.g.
`/  .` instead of `/  \`. This is deliberate, not a typo — a real backslash
at the end of a `//` line comment is a C++ line-continuation escape, which
splices the following source line into the comment; this previously caused
a `-Wcomment` build warning during development.

---

### `include/MinHeap.h` / `src/MinHeap.cpp`

**Purpose:** an array-backed binary min-heap keyed on integer distance,
used exclusively as `Graph::dijkstra`'s priority queue, with an auxiliary
`pos[]` array giving O(log V) `decreaseKey` by vertex id.

**Struct `HeapItem`:**
- `int vertex;`
- `int dist;`

**Class `MinHeap` members:**
- `HeapItem* arr;` — the heap array; indices `0..count-1` hold the live
  heap, satisfying the min-heap property (`arr[i].dist <= arr[2i+1].dist`
  and `arr[i].dist <= arr[2i+2].dist` wherever those children exist).
- `int* pos;` — `pos[v]` is the current index of vertex `v`'s item in
  `arr[]`, or `-1` if `v` is not currently in the heap.
- `int capacity;` — allocated size of both arrays (always `V` when
  constructed inside `dijkstra`).
- `int count;` — number of live entries.

**Invariant:** for every `i` in `0..count-1`, `pos[arr[i].vertex] == i` —
`pos[]` is always the exact inverse of `arr[]`'s vertex→index mapping. Every
operation that moves an item within `arr[]` must update `pos[]` in the same
step, or the mapping goes stale and `decreaseKey` silently edits the wrong
slot.

**Functions:**

- `MinHeap::MinHeap(int cap)`
  `arr(new HeapItem[cap]), pos(new int[cap]), capacity(cap), count(0)`, then
  `for (i=0;i<cap;++i) pos[i]=-1;` — every vertex starts "not in the heap".
  O(cap).

- `MinHeap::~MinHeap()` — `delete[] arr; delete[] pos;`. Two arrays, two
  matching frees.

- `bool isEmpty() const` — `return count == 0;`. O(1).

- `bool contains(int vertex) const` — `return pos[vertex] != -1;`. O(1) —
  the entire reason `pos[]` exists; without it this would require an
  O(count) scan of `arr[]`.

- `void swapItems(int i, int j)`
  Swaps `arr[i]`/`arr[j]` via a temporary `HeapItem`, *then* updates
  `pos[arr[i].vertex] = i; pos[arr[j].vertex] = j;` — reading the vertex
  ids *after* the swap, so each `pos[]` write correctly points the vertex
  at its *new* index. Every other heap-mutating operation routes through
  this helper, which is what keeps the `pos[]` invariant intact everywhere.

- `void heapifyUp(int i)`
  `while (i > 0 && arr[i].dist < arr[(i-1)/2].dist) { swapItems(i, (i-1)/2);
  i = (i-1)/2; }`. Bubbles the item at `i` upward via the standard 0-indexed
  binary-heap parent formula `(i-1)/2` (integer division), stopping at the
  root or once the parent is no larger. O(log count).

- `void heapifyDown(int i)`
  Loop: computes `left = 2i+1, right = 2i+2`, finds `smallest` among
  `{i, left, right}` restricted to indices `< count`, and if
  `smallest == i` (no child is smaller) breaks; otherwise
  `swapItems(i, smallest); i = smallest;` and continues. O(log count).

- `void insert(int vertex, int dist)`
  Places the item at the next free slot — `arr[count].vertex = vertex;
  arr[count].dist = dist; pos[vertex] = count; ++count;` — then
  `heapifyUp(count - 1)` to restore heap order from that leaf upward.
  O(log count).

- `bool extractMin(HeapItem& out)`
  Returns `false` if `isEmpty()`. Otherwise: `out = arr[0];` (the root is
  always the minimum, by the heap invariant), `pos[out.vertex] = -1;`
  (marks the removed vertex as no longer in the heap). Then
  `arr[0] = arr[count-1]; --count;` — moves the *last* live item into the
  vacant root slot; if `count > 0` afterward, `pos[arr[0].vertex] = 0;`
  fixes up the moved item's position, then `heapifyDown(0)` sinks it back
  into place. Returns `true`. O(log count).

- `void decreaseKey(int vertex, int newDist)`
  `int i = pos[vertex]; arr[i].dist = newDist; heapifyUp(i);`. Looks up the
  vertex's array position via `pos[]` in O(1), overwrites its distance,
  then re-heapifies upward — decreasing a key can only ever violate the
  heap property toward the root, never away from it. O(log count). No
  check that `newDist` is actually smaller than the current value or that
  `vertex` is currently in the heap — trusts its only caller,
  `Graph::dijkstra`, which calls it immediately after confirming a
  strictly-smaller relaxed distance.

**Non-obvious detail:** `extractMin`'s root-replacement is deliberately
*not* implemented as `swapItems(0, count-1)`. By the time the root slot is
overwritten, the original root item (`out`) has already been copied out and
its `pos[]` entry cleared to `-1`; calling `swapItems` at that point would
attempt to write `pos[out.vertex]` again for a vertex that has just been
logically removed, corrupting the invariant. Doing the move by hand (read
`arr[count-1]`, write it into `arr[0]`, fix only the *moved* item's
`pos[]` entry) avoids ever touching the just-extracted vertex's `pos[]` a
second time.

---

### `include/DSU.h` / `src/DSU.cpp`

**Purpose:** a disjoint-set-union (union-find) structure used exclusively
by `Graph::kruskalMST` to detect cycles while building the minimum
spanning tree.

**Class `DSU` members:**
- `int* parent;` — `parent[x]` is x's parent in the forest representation;
  a root is its own parent.
- `int* rank_;` — an upper-bound heuristic on the height of the tree rooted
  at `x`, used only to decide attachment direction during union (the
  trailing underscore avoids shadowing concerns with the name `rank`).
- `int n;` — number of elements.

**Invariant:** following `parent[x]` repeatedly always terminates at a root
(`parent[root] == root`) — true at construction (every element starts as
its own root) and preserved by both `find`'s path compression and
`unionSet`'s always-attach-under-a-root logic.

**Functions:**

- `DSU::DSU(int n_)`
  `parent(new int[n_]), rank_(new int[n_]), n(n_)`, then
  `for (i=0;i<n;++i) { parent[i]=i; rank_[i]=0; }` — every element starts
  as its own singleton set. O(n).

- `DSU::~DSU()` — `delete[] parent; delete[] rank_;`. In this codebase,
  `DSU` is only ever a stack-local inside `Graph::kruskalMST`
  (`DSU dsu(V);`), never heap-allocated, so this destructor runs
  automatically via RAII when `kruskalMST` returns.

- `int find(int x)`
  `if (parent[x] != x) parent[x] = find(parent[x]); return parent[x];` —
  recursive, with path compression: the recursive call finds `x`'s
  ultimate root; the assignment then rewrites `x`'s *own* parent pointer to
  point directly at that root, short-circuiting whatever chain of
  intermediate ancestors used to sit between them, before returning it.
  Every call flattens part of the tree it walks. Amortized nearly O(1)
  (formally O(α(n)), the inverse Ackermann function, once combined with
  union-by-rank); a single call before any compression has occurred is
  worst-case O(n) (a degenerate chain).

- `bool unionSet(int a, int b)`
  `ra = find(a); rb = find(b);`. If `ra == rb`, `a` and `b` are already in
  the same set — merging would create a cycle, so returns `false` with no
  mutation. Otherwise attaches the shorter tree under the taller:
  `rank_[ra] < rank_[rb]` → `parent[ra] = rb`; `rank_[ra] > rank_[rb]` →
  `parent[rb] = ra`; equal ranks → `parent[rb] = ra; ++rank_[ra];`
  (arbitrarily attaches `rb` under `ra`, bumping `ra`'s rank since the
  merged tree may now be one level taller). Returns `true`. O(α(n))
  amortized, dominated by the two `find` calls.

**Non-obvious detail:** `unionSet`'s `false` return doubles directly as
Kruskal's cycle detector — `Graph::kruskalMST` uses the boolean return
(`if (dsu.unionSet(...)) { take the edge }`) with no separate
cycle-checking logic of its own; DSU's ordinary "are these already
connected" semantics *are* Kruskal's cycle test.

---

### `include/Graph.h` / `src/Graph.cpp`

**Purpose:** a weighted, undirected graph over a fixed vertex count, stored
as an adjacency list, providing hub-name management, edge mutation (for
simulating traffic jams and roadblocks), Dijkstra's shortest path, and
Kruskal's minimum spanning tree.

**Struct `AdjNode`** (one node per edge *direction* — every undirected edge
exists as two of these, one in each endpoint's list):
- `int dest;` — the neighboring vertex this edge leads to.
- `int weight;` — current travel time in minutes (mutable via traffic jams).
- `int baseWeight;` — the original free-flow time, set once at construction
  and never modified afterward — what `resetTraffic()` restores `weight` to.
- `AdjNode* next;` — next node in this vertex's list.
- `AdjNode(int d, int w) : dest(d), weight(w), baseWeight(w), next(nullptr) {}` —
  both `weight` and `baseWeight` start equal; they only diverge once
  `updateWeight` changes `weight` alone.

**Struct `Edge`** (flat, non-linked representation used only by Kruskal's
algorithm, which needs to globally sort edges rather than walk them
per-vertex):
- `int src, dest, weight;`

**Class `Graph` members:**
- `AdjNode** adj;` — array of `V` list-head pointers, one per vertex.
- `char** names;` — array of `V` heap-allocated 32-byte name buffers,
  parallel to `adj`.
- `int V;` — fixed vertex count, set once at construction. `main.cpp`
  always constructs with `MAX_HUBS = 15`.
- `void mergeSort(Edge*, int, int)`, `void merge(Edge*, int, int, int)` —
  private, used only by `kruskalMST`.

**Invariants:** every edge is represented *twice* — once as an `AdjNode`
in `adj[u]` (`dest=v`) and once in `adj[v]` (`dest=u`) — maintained by
`addEdge` inserting both, and `removeEdge`/`updateWeight` always operating
on both lists together. `names[v]` is always a valid null-terminated string
of at most 31 characters plus terminator; an unnamed vertex slot is
signaled by `names[v][0] == '\0'` (checked by `display()` and by
`main.cpp`'s `readHub()`).

**Functions:**

- `Graph::Graph(int vertices)`
  `: V(vertices)`, then `adj = new AdjNode*[V]; names = new char*[V];`,
  then `for (i=0;i<V;++i) { adj[i]=nullptr; names[i]=new char[32];
  names[i][0]='\0'; }` — every vertex starts with no edges and an empty
  name. O(V) time; allocates `2 + V` heap blocks.

- `Graph::~Graph()`
  For each vertex, walks its adjacency list, saving `p->next` before
  `delete p` for each node (same save-before-delete discipline seen in
  every other linked structure in this codebase), then frees
  `names[i]` (`delete[] names[i]`). Only after every vertex's list and
  name buffer are freed does it free the two top-level arrays
  (`delete[] adj; delete[] names;`). Order matters, per the code's own
  comment: once `adj`/`names` themselves are gone, there is no remaining
  pointer through which to reach any per-vertex data. O(V + E).

- `void setHubName(int v, const char* name)`
  `strncpy(names[v], name, 31); names[v][31] = '\0';` — same
  copy-then-explicit-terminate pattern as `Order`'s constructor, for the
  same reason (`strncpy` doesn't guarantee termination). No bounds check
  on `v`. O(len(name)) bounded by 31.

- `const char* hubName(int v) const` — `return names[v];`. O(1). No
  bounds check on `v`.

- `int vertexCount() const` — `return V;`. O(1).

- `int findHubByName(const char* name) const`
  Linear scan of all `V` names via `strcmp`, returns the first match's
  index or `-1`. O(V).

- `int edgeWeight(int u, int v) const`
  Walks `adj[u]` for a node with `dest == v`; returns its `weight` or `-1`
  if not found. O(degree(u)). No bounds check on `u`.

- `void addEdge(int u, int v, int w)`
  Creates two separate `AdjNode` allocations, one head-inserted into
  `adj[u]` (`dest=v`), one into `adj[v]` (`dest=u`), both starting with the
  same weight `w`. O(1). These are two independent heap objects from this
  point on — mutating one direction's `weight` does not automatically
  affect the other; callers that mutate weight (`updateWeight`) always
  touch both.

- `bool updateWeight(int u, int v, int newW)`
  Walks `adj[u]` for `dest==v`, sets its `weight=newW` and records
  `foundU` if found. Independently walks `adj[v]` for `dest==u`, same
  treatment for `foundV`. Returns `foundU && foundV`. Both searches always
  run, even if the first already failed — the function does not
  short-circuit. Only `weight` is touched; `baseWeight` is left exactly as
  `addEdge` set it, which is what lets `resetTraffic()` later undo this.
  O(degree(u) + degree(v)).

- `bool removeEdge(int u, int v)`
  For each direction independently: walks the list with an explicit `prev`
  trailing one step behind the scan pointer `p`; on a match, unlinks it —
  `if (prev == nullptr) adj[u] = p->next;` (match was the list head) `else
  prev->next = p->next;` (match was mid-list) — then `delete p;`, records
  `foundU`, breaks. The `v`-direction scan (looking for `dest==u`) repeats
  the identical logic with `prev`/`p` reset. Returns `foundU && foundV`.
  O(degree(u) + degree(v)).

- `void resetTraffic()`
  Nested loop over every vertex and every `AdjNode` in its list, setting
  `p->weight = p->baseWeight;` unconditionally. O(V + E) — touches both
  directions' independent copies of each edge.

- `void display() const`
  For each vertex with a non-empty name, prints its name followed by
  `" -> name(weight)"` for every neighbor, then a newline; vertices with
  an empty name (`names[v][0]=='\0'`) are silently skipped. O(V + E).

- `DoublyLinkedList* dijkstra(int src, int dest, int& totalTime)` —
  detailed step-by-step below.

- `int kruskalMST(Edge* out, int& totalCost)` — detailed step-by-step below.

- `int collectEdges(Edge* out) const` (private)
  For every vertex `u` and every `AdjNode* p` in its list, if
  `u < p->dest`, records `Edge{u, p->dest, p->weight}` into
  `out[count++]`. Returns the final `count`. The `u < p->dest` guard is
  what prevents each undirected edge — which exists as two `AdjNode`s —
  from being recorded twice: it keeps only the copy where the
  smaller-indexed vertex is treated as the "source". O(V + E). A temporary
  instrumented run during development confirmed this returns exactly 22
  against the shipped data file (matching its declared `EDGES 22`), not 44.

- `void merge(Edge* e, int left, int mid, int right)` (private)
  Standard merge-sort merge step over the `weight` field. Allocates a
  temporary `Edge* temp = new Edge[right-left+1]`, two-pointer-merges
  (`i` from `left`, `j` from `mid+1`), comparing `e[i].weight <=
  e[j].weight` — the `<=`, not `<`, makes the sort stable, preserving
  equal-weight edges' original relative order — drains whichever side has
  leftovers, copies `temp` back into `e[left..right]`, frees `temp`.
  O(right-left) time and space per call.

- `void mergeSort(Edge* e, int left, int right)` (private)
  `if (left >= right) return;` (0 or 1 elements). Otherwise
  `mid = left + (right-left)/2;` — this form, rather than
  `(left+right)/2`, avoids integer overflow for large indices (not that it
  matters at this program's scale, but is the textbook-safe form) —
  recursively sorts both halves, then `merge`s. O(E log E) time, O(E)
  auxiliary space (a fresh temp buffer per merge call, not shared).

- `int kruskalMST(Edge* out, int& totalCost)`
  Allocates a worst-case-sized scratch array `Edge* all = new Edge[V*V]`,
  fills it via `collectEdges(all)` (returning the real count `m`),
  sorts it via `mergeSort(all, 0, m-1)`, constructs a fresh `DSU dsu(V)`,
  and greedily walks the sorted edges (stopping once `taken == V-1`, the
  edge count of a spanning tree): for each, calls
  `dsu.unionSet(all[i].src, all[i].dest)` — if `true` (no cycle), keeps
  the edge (`out[taken++] = all[i]`) and adds its weight to `totalCost`;
  if `false`, skips it. Frees `all`, returns `taken`. O(E log E),
  dominated by the sort. If the graph is disconnected, `taken` comes back
  less than `V-1` — the function itself treats this as an ordinary return
  value, not an error; `main.cpp`'s `showBackboneNetwork` is what checks
  for the shortfall and prints a warning instead of a partial MST.

**`dijkstra` — step by step:**

1. Allocates `dist[V]` (init `INT_MAX` everywhere), `parent[V]` (init
   `-1`), `done[V]` (init `false`).
2. `dist[src] = 0;`
3. Builds `MinHeap heap(V)` and inserts every vertex with its current
   `dist[]` value: `for (i=0;i<V;++i) heap.insert(i, dist[i]);` — the
   source starts at distance 0, everything else at "infinity".
4. Main loop: `while (!heap.isEmpty())`, each iteration
   `heap.extractMin(top)` pulls the currently-closest not-yet-finalized
   vertex `u = top.vertex`.
5. Two early-exit checks on `u`: if `dist[u] == INT_MAX`, every remaining
   heap entry is also unreachable (the heap always yields the smallest
   remaining distance next, and infinity is the largest possible value) —
   `break`. If `u == dest`, the destination's shortest distance is now
   finalized (nothing left in the heap could offer a shorter path to it,
   by the same argument) — `break`. This is a lazy early termination; the
   algorithm does not finish relaxing the whole graph once its actual
   target is reached.
6. `done[u] = true;`
7. Relaxation: for every neighbor `p` in `u`'s adjacency list, if
   `!done[p->dest]` and `dist[u] != INT_MAX` (a defensive check, given
   step 5's early exit should already guarantee this) and
   `dist[u] + p->weight < dist[p->dest]`, then
   `dist[p->dest] = dist[u] + p->weight; parent[p->dest] = u;` and
   `heap.decreaseKey(p->dest, dist[p->dest])` keeps the heap's key for
   that vertex synchronized with the just-lowered `dist[]` value.
8. After the loop, if `dist[dest] == INT_MAX`, the destination was never
   reached — frees the three scratch arrays, returns `nullptr`.
9. Otherwise `totalTime = dist[dest];`.
10. Reconstructs the path: starting at `v = dest`, repeatedly
    `v = parent[v]` until `v == -1` (which only happens once it steps past
    `src`, since `parent[src]` was never set), calling
    `path->insertAtFront(v)` at every step, including both `dest` and
    `src`. Because the walk runs dest→...→src but each hub is pushed to
    the *front* of a list that starts empty, the finished list ends up in
    `src → ... → dest` order.
11. Frees the three scratch arrays, returns `path` — ownership of this
    heap-allocated `DoublyLinkedList` transfers to the caller (see Memory
    Ownership).

Overall complexity: each of the `V` vertices is inserted once (O(log V))
and extracted once (O(log V)); each of the `E` edges triggers at most one
`decreaseKey` (O(log V)) — **O((V+E) log V)** total. Space: O(V) for the
three scratch arrays plus the heap's own O(V) internal storage.

---

### `include/MapView.h` / `src/MapView.cpp`

**Purpose:** a presentation-only module — no data structures or algorithms
of its own — reading through `Graph` and `DoublyLinkedList`'s existing
public interfaces to render a hardcoded Ring Road diagram, a one-line route
chain, section headings, and horizontal rules. Its header comment marks it
complete and not to be edited. All output is restricted to plain ASCII
because the target console codepage renders box-drawing characters and
em-dashes as mojibake.

**File-local (`static`, not exposed via the header) state and helper:**

- `RING_BALAJU=3, RING_GONGABU=9, RING_CHABAHIL=4, RING_KALANKI=1,
  RING_TINKUNE=12, RING_BALKHU=13, RING_SATDOBATO=10, RING_KOTESHWOR=2` —
  the eight vertex ids (matching `data/kathmandu_map.txt`'s numbering) that
  sit on the Ring Road cycle, hardcoded because the diagram's layout is
  fixed regardless of the runtime graph or route.
- `SLOT_W = 11` — fixed slot width, sized for the widest ring hub name,
  `"Satdobato"` (9 characters), plus 2 bracket characters.
- `static void slot(char* out, const Graph& g, int hub, const
  DoublyLinkedList* route)` — renders one hub name into a fixed-width,
  centered, optionally-bracketed slot. Looks up the name via
  `g.hubName(hub)`; decides bracketing via
  `route != nullptr && route->contains(hub)` (so `route = nullptr`, as
  passed by `displayCityMap`, always renders the bare ring with no
  highlighting); formats into a local buffer via `snprintf` (`"[%s]"` or
  `"%s"`); computes `len`, clamped defensively to `SLOT_W` if longer
  (silent truncation, not an error); computes `lpad`/`rpad` to center it,
  with any odd leftover space going to the right
  (`rpad = SLOT_W - len - lpad`); writes `lpad` spaces, the content, then
  `rpad` spaces, plus a terminator, into the caller's buffer.
- `BAR = "     |     "`, `GAP = "           "` — two more `SLOT_W`-wide
  static strings: a centered vertical bar and a blank field, used for the
  diagram's connecting spokes.

**Functions:**

- `void drawRingMap(const Graph& g, const DoublyLinkedList* route)`
  Declares eight local `char[32]` buffers, calls `slot()` once per ring
  hub to fill each, then prints a fixed five-line diagram: a top row
  (Balaju — Gongabu — Chabahil, joined by `"-----"`), a spoke row (`BAR`,
  `GAP`, `BAR`), a middle row (Kalanki, blank, Tinkune), another spoke row,
  and a bottom row (Balkhu — Satdobato — Koteshwor). Ends with a legend
  line that differs by whether `route` was non-null
  (`"[ ] = on route ..."`) or null (`"Ring Road only; radial spokes not
  shown"`). O(1) — always exactly 8 hub lookups and a fixed number of
  `cout` calls, independent of the graph's or route's actual size.

- `void drawRouteChain(const Graph& g, const DoublyLinkedList& route, int totalTime)`
  Walks `route.headNode()` and `node->next` (reading only through the
  public accessor, never touching a private member). If empty, prints
  `"    (empty route)\n"` and returns. Otherwise tracks a running output
  column `col` (starting at 4, matching the printed indent) and, before
  each hub, wraps to a new 8-space-indented line if printing it would push
  `col` past 72 (only once at least one hub is already on the current
  line, `col > 4`, so it never wraps before anything's been written).
  Prints the hub's name, advances `col`. If there's a next hub, looks up
  the edge weight via `g.edgeWeight(...)`, formats an arrow like
  `" --6--> "` via `snprintf` into a small local buffer (or
  `" --?--> "` if `edgeWeight` returned `-1`, a defensive fallback for a
  route containing two non-adjacent hubs), prints it, advances `col`
  further. After the walk, prints a summary:
  `"Total: " + totalTime + " min across " + route.size() + " hubs"`.
  O(n) in the route length.

- `void drawHeading(const char* title)`
  Prints `"\n== " + title + " "` followed by enough `=` characters to pad
  the line to a fixed 44-character target width (`44 - len(title)` dashes),
  then two newlines. O(len(title)).

- `void drawRule(int width)`
  Prints `width` `-` characters then a newline. O(width). *Declared in the
  header but not called anywhere in `main.cpp` or elsewhere in
  `MapView.cpp`.*

**Non-obvious detail:** this is the only file in the project that includes
`<cstdio>` (for `snprintf`) alongside `<iostream>`/`<cstring>` — a
deliberate departure from the minimal header set used everywhere else,
justified by `snprintf`'s bounded, safe formatting being exactly what's
needed to build small fixed strings (arrow labels, bracketed hub names)
without risking a buffer overrun — the same defensive-bounding principle
later applied via `cin.width()` calls in `main.cpp`.

---

### `main.cpp`

**Purpose:** program entry point; owns every top-level data-structure
instance as a global pointer (see Global State); implements the menu loop
and all twelve menu-option handler functions; loads the map data file;
provides the shared input-reading helpers (`readInt`, `readHub`) every
handler needing numeric or hub input goes through.

**Free functions, in file order:**

- `bool loadMap(const char* path)`
  Opens `path` via `ifstream fin(path)`; returns `false` immediately if it
  fails to open. Parses the file using `fin >>` (formatted extraction,
  which already skips whitespace including newlines) plus manual
  comment-skipping: reads a `token`, and while it is exactly `"#"` (every
  comment line in the data file begins with `"# "` — a hash followed by a
  space — so extracting the first whitespace-delimited token off such a
  line always yields the bare string `"#"`), calls
  `fin.ignore(10000, '\n')` to discard the rest of the line and reads the
  next token, repeating until a non-comment token appears. Expects that
  token to be exactly `"HUBS"`; if not, or if the stream is already bad,
  returns `false`. Reads an integer hub count, then loops that many times
  reading an `id`/`name` pair and calling `city->setHubName(id, name)`,
  checking `!fin` after each pair and bailing with `false` on failure.
  Repeats the identical comment-skip-then-expect-keyword pattern for
  `"EDGES"`, reads an edge count, then loops that many times: skips any
  `"#"` tokens exactly as before (comments can also appear between edge
  triples, not only before the section header), then for a genuine data
  token, manually parses it as the source vertex id by hand
  (`for` loop, `u = u*10 + (token[i]-'0')`) — done this way because the
  token was already read as a string in order to allow the comment check —
  then reads `v` and `w` directly as integers via `fin >> v >> w`, checks
  for failure, and calls `city->addEdge(u, v, w)`. Returns `true` once
  every edge has been read. O(hubs + edges) in the file.

  *Non-obvious detail:* the manual digit-by-digit parse of `u` does not
  validate that `token` is actually all-digits — it blindly applies the
  digit-to-value arithmetic to whatever characters are present, which
  would produce garbage for a malformed non-numeric, non-`"#"` token in
  the edges section. The function has no explicit defense against that
  specific shape of malformed input, though such a file would very likely
  already have failed one of the earlier `!fin` or keyword checks first.

  **Data file format expected** (see `data/kathmandu_map.txt`): a line
  `HUBS n`, then `n` lines each with a hub id and name; a blank line and/or
  comment lines (starting with `#`) may appear anywhere between tokens; a
  line `EDGES m`, then `m` lines each with `u v w` (source vertex, dest
  vertex, weight in minutes). All values are whitespace-separated; there
  is no fixed column alignment requirement since parsing is entirely
  stream-extraction based.

- `void printHeader()`
  Prints two fixed lines of program banner text. O(1).

- `int readInt(const char* prompt)`
  Prints `prompt`, attempts `cin >> x`. On success returns `x`. On
  failure: if `cin.eof()`, clears the error state and returns `0` (which,
  at every call site in this program, is the menu's own "Exit" choice — an
  exhausted or closed stdin at the main menu produces a clean shutdown
  rather than a loop). On any other failure (e.g. non-numeric text),
  clears the error state, discards the rest of the offending line via
  `cin.ignore(10000, '\n')` (so the bad token isn't re-read as the next
  prompt's input), and returns `-1` (which matches no menu `case`, falling
  through to `default: "Invalid option."`). O(1) plus whatever `ignore`
  discards.

- `int readHub(const char* prompt)`
  Loops until it obtains a valid hub, re-prompting indefinitely on
  anything invalid, *except* it returns `-1` immediately on genuine
  end-of-stream. Each iteration: prints `prompt`, calls
  `cin.width(sizeof buf)` (`buf` is a local `char[64]`) immediately before
  `cin >> buf` — `istream::width()` sets a one-shot maximum field width
  for the very next formatted extraction and auto-resets to 0 afterward,
  which is why it must be re-issued inside the loop before every single
  read rather than once outside it; without it, `operator>>(istream&,
  char*)` has no inherent bound and writes past a fixed buffer for
  sufficiently long input. If the extraction fails: on end-of-file
  specifically, clears the stream and returns `-1`; otherwise clears the
  stream, discards the rest of the line, and `continue`s (re-prompting).
  On success, checks whether every character in `buf` is a decimal digit
  (`isNumeric`, via a manual character-range check, deliberately avoiding
  `<cctype>`); if so, converts the digit string to `id` the same manual
  way `loadMap` does, returning it only if it is a currently-named,
  in-range vertex (`id >= 0 && id < city->vertexCount() &&
  city->hubName(id)[0] != '\0'`); if not purely numeric, looks it up by
  name via `city->findHubByName(buf)`, returning it if found. If neither
  branch returned, prints `"Unknown hub"` and loops. Complexity per
  successful call: O(len(input)) for the digit scan, plus either O(1)
  (numeric-id path) or O(V) (`findHubByName`'s linear scan) — the number
  of failed attempts before a successful (or EOF) return is unbounded,
  since invalid-but-well-formed input re-prompts forever by design.

- `void placeOrder()` — see the full Data Flow trace above (§3, step 1).
  In brief: checks `orderQueue->isFull()` first (before prompting for
  anything); reads the customer name with the same `cin.width()` bounding
  as `readHub`; calls `readHub` twice, checking each result for the
  negative "input closed" sentinel and printing `"Input closed - order
  cancelled."` before returning immediately if hit; on two valid hubs,
  constructs the `Order` and attempts `enqueue`, also calling
  `history->insert` and incrementing `nextOrderId` on success.

- `void viewPendingOrders()`
  Prints a heading via `drawHeading`, delegates to `orderQueue->display()`.

- `void dispatchNextOrder()` — see the full Data Flow trace above (§3, step
  2). In brief: dequeues the front order, runs `dijkstra`, bails with a
  "no route" message on unreachability (the order is lost at this point —
  dequeued but never re-enqueued or otherwise recorded as failed), or on
  success updates `activeOrder`/`activeRoute`/`cleared`/`onDelivery`/the
  tree's status and renders the result via `MapView`.

- `void simulateTrafficJam()`
  Reads two hubs via `readHub` (each checked for the cancel sentinel,
  returning immediately if hit) and a new weight via `readInt`, calls
  `city->updateWeight(u, v, w)`, reporting success (with a hint to
  re-dispatch to see the effect) or "no direct road" failure.

- `void resetTraffic()`
  Calls `city->resetTraffic()`, prints a confirmation. Note: this is a
  *different* function from the class method `Graph::resetTraffic()` it
  calls — same name, different scope, unambiguous in C++.

- `void navigateRoute()`
  Entry guard: `if (!onDelivery || activeRoute == nullptr)` prints "No
  active delivery" and returns. Otherwise loops (`while (!finished)`):
  prints the sub-menu, reads one character via `cin >> ch`. Checks
  extraction failure *first* — prints `"Input closed - leaving
  navigation."`, clears the stream, and `break`s the whole loop (this
  guards against a failed read leaving `ch` at its stale previous value,
  which previously caused the same `switch` case to silently re-execute
  forever — see the Non-Obvious Detail below). Uppercase is folded to
  lowercase by hand (`if (ch >= 'A' && ch <= 'Z') ch = ch - 'A' + 'a';`)
  before the `switch`. The six cases:
  - `'a'`: calls `advanceDriver()`.
  - `'b'`: calls `activeRoute->movePrev()` directly; reports the new
    current hub on success, or "Already at the first hub" on failure.
  - `'c'`: recomputes the route's total time from scratch by walking
    `activeRoute->headNode()` and summing `city->edgeWeight(...)` between
    each consecutive pair (rather than reusing any previously stored
    total, so this always reflects the *current* live weights and the
    *current* route shape even if traffic or an emergency pickup changed
    things since dispatch), then renders via `drawRouteChain`/`drawRingMap`.
  - `'d'`: reads a target hub and a new hub via `readHub` (each checked
    for the cancel sentinel, `break`-ing out of the `switch` — not the
    whole loop — on cancellation, returning the user to the sub-menu
    rather than exiting navigation entirely), then calls
    `activeRoute->insertAfter(target, newHub)`, reporting success or "not
    on the current route".
  - `'e'`: calls `handleRoadblock()`.
  - `'f'`: calls `history->updateStatus(activeOrder.orderId,
    STATUS_DELIVERED)`, prints completion, sets `onDelivery = false`, sets
    `finished = true` — the only case that ends the loop via its own
    condition rather than a `break`.
  - default: prints `"Invalid option."`, loops back.

- `void advanceDriver()`
  Reads the current hub via `activeRoute->currentHub()` (bails with "No
  active route" if the cursor is unset). Attempts
  `activeRoute->moveNext()` (bails with "Already at the final hub" on
  failure). On success, pushes the hub *just left* — the one read before
  the move, not the new current one — onto `cleared`, then reports the new
  current hub.

- `void handleRoadblock()` — see the full Data Flow trace above (§3, step
  3, `'e'`). In brief: identifies the blocked edge as the one directly
  ahead of the driver's current position (peeked via a
  moveNext/currentHub/movePrev sequence that leaves the cursor exactly
  where it started), removes that edge, pops `cleared` for a retreat point
  (falling back to the current position if the stack is empty), reroutes
  from there to the order's destination, and `delete`s the old
  `activeRoute` *before* overwriting the pointer with the new one.

- `void showBackboneNetwork()`
  Calls `city->kruskalMST(mst, totalCost)` into a fixed local
  `Edge mst[MAX_HUBS]` (sized to the maximum possible `V-1`). If the
  returned count is less than `V-1`, prints a disconnected-graph warning
  and stops; otherwise lists every returned edge as
  `"HubA -- HubB (weight min)"` and a total-cost summary line.

- `void displayCityMap()`
  Prints a heading, delegates to `city->display()`, then calls
  `drawRingMap(*city, nullptr)` (no route to highlight).

- `void lookUpOrder()`
  Reads an order id via `readInt`, calls `history->find(id, o)`, prints
  the order's full details (both hub names looked up via
  `city->hubName`) or a "not found" message.

- `void showOrderHistory()`
  Prints a heading, delegates to `history->displayInorder()`.

- `void showTreeStats()`
  Prints a heading, delegates to `history->displayStats()`.

- `void cleanup()`
  Deletes all five heap-owned globals (`city`, `orderQueue`, `history`,
  `cleared`, `activeRoute`) and sets each to `nullptr` afterward (a
  defensive measure against later use-after-free, though nothing in the
  current code reads them again before `main()` returns). `delete` on a
  still-`nullptr` `activeRoute` (if no order was ever dispatched in the
  session) is well-defined as a no-op in C++, so this path is safe.

- `int main()`
  Allocates the four permanent global structures, calls `loadMap`
  (printing a warning but not aborting if it fails, leaving `city` with no
  hubs/edges in that case), prints the header, then runs the menu loop:
  repeatedly prints the menu, reads a choice via `readInt`, dispatches via
  a `switch` (case `0` prints "Shutting down." — the loop actually exits
  via the `while (choice != 0)` guard being re-checked on the next
  iteration, not by any explicit `break`/`return` inside the case). Once
  the loop exits, calls `cleanup()`, returns `0`.

**Non-obvious detail #1:** `navigateRoute`'s `cin >> ch` EOF guard exists
because of a bug found during development: a failed single-character
extraction leaves `ch` holding its *stale* previous value (the standard
does not modify the target on extraction failure), so — before the guard
was added — a Ctrl+Z (Windows EOF) sent while inside case `'d'` (emergency
pickup, itself now guarded against its own `readHub` calls returning the
cancel sentinel) would `break` back into the sub-menu loop, immediately
fail the next `cin >> ch` read again due to still-exhausted input, leave
`ch` unchanged at `'d'`, and silently re-enter the same case forever — a
live hang, not merely a script-only edge case, since Ctrl+Z is a real
interactive EOF signal on Windows.

**Non-obvious detail #2:** `printMenu()` — defined immediately after
`main()`, forward-declared before it — is presentation text hardcoded
directly in `main.cpp` rather than routed through `MapView`, even though
`MapView` exists specifically as this project's presentation layer.

---

## 5. Memory Ownership

Every `new` in the codebase, paired with where it is freed:

| Allocation | Site | Owner | Freed at |
|---|---|---|---|
| `Order[cap]` | `CircularQueue::CircularQueue` | the `CircularQueue` instance | `CircularQueue::~CircularQueue` (`delete[] arr`) |
| `int[n_]` (×2: `parent`, `rank_`) | `DSU::DSU` | the `DSU` instance | `DSU::~DSU`; `DSU` is always a stack-local inside `Graph::kruskalMST`, so this happens automatically via RAII when `kruskalMST` returns |
| `RouteNode` | `DoublyLinkedList::insertAtEnd`, `::insertAtFront`, `::insertAfter` | the owning `DoublyLinkedList` | `DoublyLinkedList::deleteNode` (one node) or `::clear` / `~DoublyLinkedList` (all remaining nodes) |
| `AdjNode*[V]` and `char*[V]` (top-level arrays) | `Graph::Graph` | the `Graph` instance | `Graph::~Graph` |
| `char[32]` (×V, one per vertex name) | `Graph::Graph` | the `Graph` instance | `Graph::~Graph` (`delete[] names[i]` per vertex) |
| `AdjNode` (×2 per `addEdge` call) | `Graph::addEdge` | the `Graph` instance (both directions) | `Graph::~Graph` (walks every list) or `Graph::removeEdge` (frees exactly the one matched node per direction) |
| `int[V]` (×2: `dist`, `parent`) + `bool[V]` (`done`) | `Graph::dijkstra` | local to that call | freed before every `return` inside `dijkstra` (both the unreachable-early-return and the success path) |
| `DoublyLinkedList` (the route) | `Graph::dijkstra` (`new DoublyLinkedList()`) | **transfers to the caller** | `main.cpp`: either replaced (old one explicitly `delete`d first) in `dispatchNextOrder`/`handleRoadblock`, or finally freed by `cleanup()` at program exit |
| `Edge[size]` (temp buffer) | `Graph::merge` | local to that call | `delete[] temp` at the end of the same call |
| `Edge[V*V]` (`all`) | `Graph::kruskalMST` | local to that call | `delete[] all` on the single exit path |
| `StackNode` | `LinkedStack::push` | the owning `LinkedStack` | `LinkedStack::pop` (one node) or `::clear` / `~LinkedStack` (all remaining nodes) |
| `HeapItem[cap]` and `int[cap]` (`pos`) | `MinHeap::MinHeap` | the `MinHeap` instance | `MinHeap::~MinHeap`; `MinHeap` is always a stack-local inside `Graph::dijkstra`, freed automatically via RAII when `dijkstra` returns |
| `TreeNode` | `OrderTree::insertNode` (the only site in the program that allocates one) | the owning `OrderTree` | `OrderTree::destroy` (post-order walk from `~OrderTree`) — individual nodes are never freed one at a time; the tree only ever grows until the whole structure is torn down |
| `Graph`, `CircularQueue`, `OrderTree`, `LinkedStack` (the four permanent globals) | `main()` | global, for the process lifetime | `cleanup()`, called once at the end of `main()` |

**The one ownership transfer worth calling out explicitly:** `Graph::dijkstra`
returns a heap-allocated `DoublyLinkedList*` that the function itself does
not free — its header comment states "Caller owns the returned list." Both
call sites in `main.cpp` honor this: `dispatchNextOrder` assigns the
result directly to `activeRoute` after `delete`-ing whatever `activeRoute`
previously held; `handleRoadblock` does the same, assigning to a local
`newRoute` first, then `delete activeRoute;` immediately before
`activeRoute = newRoute;`. Either way, at most one route is ever alive
without a pointer to it, and the final one is freed by `cleanup()`.

---

## 6. Call Graph

Arrows read "calls". Only calls between functions documented in this file
are shown; standard library calls (`cout`, `strcmp`, etc.) are omitted.

```
main()
 ├─ loadMap()
 │   ├─ Graph::setHubName()
 │   └─ Graph::addEdge()
 ├─ printHeader()
 ├─ readInt()
 └─ [menu switch, once per loop iteration]
     ├─ placeOrder()
     │   ├─ CircularQueue::isFull()
     │   ├─ readHub()
     │   │   ├─ Graph::vertexCount()
     │   │   ├─ Graph::hubName()
     │   │   └─ Graph::findHubByName()
     │   ├─ Order::Order(id, name, src, dst)
     │   ├─ CircularQueue::enqueue()
     │   └─ OrderTree::insert()
     │       └─ OrderTree::insertNode()          [recursive]
     │           ├─ OrderTree::updateHeight()
     │           │   └─ OrderTree::nodeHeight()
     │           └─ OrderTree::rebalance()
     │               ├─ OrderTree::balanceFactor()
     │               │   └─ OrderTree::nodeHeight()
     │               ├─ OrderTree::rotateRight()
     │               │   └─ OrderTree::updateHeight()
     │               └─ OrderTree::rotateLeft()
     │                   └─ OrderTree::updateHeight()
     │
     ├─ viewPendingOrders()
     │   └─ CircularQueue::display()
     │
     ├─ dispatchNextOrder()
     │   ├─ CircularQueue::dequeue()
     │   ├─ Graph::dijkstra()
     │   │   ├─ MinHeap::MinHeap()
     │   │   ├─ MinHeap::insert()
     │   │   │   └─ MinHeap::heapifyUp()
     │   │   │       └─ MinHeap::swapItems()
     │   │   ├─ MinHeap::isEmpty()
     │   │   ├─ MinHeap::extractMin()
     │   │   │   └─ MinHeap::heapifyDown()
     │   │   │       └─ MinHeap::swapItems()
     │   │   ├─ MinHeap::decreaseKey()
     │   │   │   └─ MinHeap::heapifyUp()
     │   │   └─ DoublyLinkedList::insertAtFront()
     │   ├─ DoublyLinkedList::resetCursor()
     │   ├─ LinkedStack::clear()
     │   ├─ OrderTree::updateStatus()
     │   │   └─ OrderTree::findNode()            [recursive]
     │   ├─ MapView::drawHeading()
     │   ├─ MapView::drawRouteChain()
     │   │   ├─ DoublyLinkedList::headNode()
     │   │   └─ Graph::edgeWeight()
     │   └─ MapView::drawRingMap()
     │       └─ Graph::hubName(), DoublyLinkedList::contains()   [via slot()]
     │
     ├─ simulateTrafficJam()
     │   ├─ readHub()
     │   ├─ readInt()
     │   └─ Graph::updateWeight()
     │
     ├─ resetTraffic()  [menu handler]
     │   └─ Graph::resetTraffic()
     │
     ├─ navigateRoute()
     │   ├─ advanceDriver()
     │   │   ├─ DoublyLinkedList::currentHub()
     │   │   ├─ DoublyLinkedList::moveNext()
     │   │   └─ LinkedStack::push()
     │   ├─ DoublyLinkedList::movePrev()          ['b' case]
     │   ├─ Graph::edgeWeight(), MapView::drawRouteChain(), MapView::drawRingMap()  ['c' case]
     │   ├─ readHub(), DoublyLinkedList::insertAfter()   ['d' case]
     │   ├─ handleRoadblock()                     ['e' case]
     │   │   ├─ DoublyLinkedList::currentHub()
     │   │   ├─ DoublyLinkedList::moveNext() / ::movePrev()
     │   │   ├─ Graph::removeEdge()
     │   │   ├─ LinkedStack::pop()
     │   │   ├─ Graph::dijkstra()                 [same call tree as above]
     │   │   ├─ DoublyLinkedList::resetCursor()
     │   │   └─ MapView::drawRouteChain(), MapView::drawRingMap()
     │   └─ OrderTree::updateStatus()              ['f' case]
     │
     ├─ showBackboneNetwork()
     │   ├─ MapView::drawHeading()
     │   └─ Graph::kruskalMST()
     │       ├─ Graph::collectEdges()
     │       ├─ Graph::mergeSort()                [recursive]
     │       │   └─ Graph::merge()
     │       └─ DSU::unionSet()
     │           └─ DSU::find()                   [recursive]
     │
     ├─ displayCityMap()
     │   ├─ MapView::drawHeading()
     │   ├─ Graph::display()
     │   └─ MapView::drawRingMap()
     │
     ├─ lookUpOrder()
     │   ├─ readInt()
     │   └─ OrderTree::find()
     │       └─ OrderTree::findNode()             [recursive]
     │
     ├─ showOrderHistory()
     │   └─ OrderTree::displayInorder()
     │       └─ OrderTree::inorder()              [recursive]
     │
     ├─ showTreeStats()
     │   └─ OrderTree::displayStats()
     │       └─ OrderTree::height()
     │           └─ OrderTree::subtreeHeight()    [recursive]
     │
     └─ cleanup()
         ├─ Graph::~Graph()
         ├─ CircularQueue::~CircularQueue()
         ├─ OrderTree::~OrderTree()
         │   └─ OrderTree::destroy()              [recursive, post-order]
         ├─ LinkedStack::~LinkedStack()
         │   └─ LinkedStack::clear()
         └─ DoublyLinkedList::~DoublyLinkedList()
             └─ DoublyLinkedList::clear()
```
