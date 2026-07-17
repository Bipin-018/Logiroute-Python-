// ============================================================================
//  LogiRoute Kathmandu — Smart Logistics & Delivery Planner
//  Program driver: owns the global state and the menu loop.
//  NOTE: no <vector>, <queue>, <stack>, <list>, <map>, <algorithm> anywhere.
// ============================================================================
#include <iostream>
#include <fstream>
#include <cstring>

#include "include/Order.h"
#include "include/CircularQueue.h"
#include "include/LinkedStack.h"
#include "include/DoublyLinkedList.h"
#include "include/OrderTree.h"
#include "include/MapView.h"
#include "include/Graph.h"

using namespace std;

// ---------------------------------------------------------------- globals ---
const int  MAX_HUBS      = 15;
const int  QUEUE_CAPACITY = 20;

Graph*            city        = nullptr;   // the road network
CircularQueue*    orderQueue  = nullptr;   // pending orders          (Queues)
OrderTree*        history     = nullptr;   // all orders ever placed  (Tree)
DoublyLinkedList* activeRoute = nullptr;   // route being driven      (Linked list)
LinkedStack*      cleared     = nullptr;   // completed checkpoints   (Stack)
Order             activeOrder;             // order currently on the road
bool              onDelivery  = false;
int               nextOrderId = 1001;

// ------------------------------------------------------------ setup / io ---

// Parse data/kathmandu_map.txt into `city`. Falls back to hardcoded edges
// if the file is missing, so the demo never dies on a bad path.
bool loadMap(const char* path);

void printHeader();
void printMenu();
int  readInt(const char* prompt);
int  readHub(const char* prompt);   // accept name or id, re-prompt on bad input

// ------------------------------------------------------ menu handlers ------

// 1 — build an Order, enqueue it. Reject if queue full.
void placeOrder();

// 2 — orderQueue->display()
void viewPendingOrders();

// 3 — dequeue -> city->dijkstra() -> activeRoute; reset cursor + stack.
//     Then: drawRouteChain(*city, *activeRoute, mins) and
//           drawRingMap(*city, activeRoute)  <- route lights up in [brackets]
void dispatchNextOrder();

// 4 — city->updateWeight(u, v, w). Prompt for the two hubs and new minutes.
//     Suggest re-running option 3 to see the route change.
void simulateTrafficJam();

// 5 — city->resetTraffic()
void resetTraffic();

// 6 — sub-menu: (a) advance  (b) reverse  (c) show route
//     (d) insert emergency pickup  (e) report roadblock  (f) finish delivery
void navigateRoute();

// 6a — activeRoute->moveNext(); push the hub just cleared onto `cleared`.
void advanceDriver();

// 6e — pop `cleared` back to the last safe hub, city->removeEdge(blocked),
//      then re-run dijkstra from that hub to activeOrder.destHub.
void handleRoadblock();

// 7 — city->kruskalMST(); print the V-1 edges and total maintenance cost.
void showBackboneNetwork();

// 8 — drawHeading, city->display(), then drawRingMap(*city, nullptr)
void displayCityMap();

// 9  — prompt for an order id, history->find(), print it.       (BST search)
void lookUpOrder();

// 10 — history->displayInorder(). Sorted by id, no sorting step. (BST traversal)
void showOrderHistory();

// 11 — history->displayStats(). Count + height.                 (the AVL demo)
void showTreeStats();

void cleanup();   // delete every heap object; called before exit

// ---------------------------------------------------------------- main -----
int main() {
    city       = new Graph(MAX_HUBS);
    orderQueue = new CircularQueue(QUEUE_CAPACITY);
    history    = new OrderTree();
    cleared    = new LinkedStack();

    if (!loadMap("data/kathmandu_map.txt")) {
        cout << "[warn] map file not found or malformed - city map is empty\n";
    }

    printHeader();

    int choice = -1;
    while (choice != 0) {
        printMenu();
        choice = readInt("Select: ");

        switch (choice) {
            case 1: placeOrder();          break;
            case 2: viewPendingOrders();   break;
            case 3: dispatchNextOrder();   break;
            case 4: simulateTrafficJam();  break;
            case 5: resetTraffic();        break;
            case 6: navigateRoute();       break;
            case 7: showBackboneNetwork(); break;
            case 8: displayCityMap();      break;
            case 9: lookUpOrder();         break;
            case 10: showOrderHistory();   break;
            case 11: showTreeStats();      break;
            case 0: cout << "Shutting down.\n"; break;
            default: cout << "Invalid option.\n";
        }
    }

    cleanup();
    return 0;
}

// ------------------------------------------------------------ stubs --------

void printMenu() {
    cout << "\n============ LogiRoute Kathmandu ============\n"
         << " 1. Place New Order          (enqueue)\n"
         << " 2. View Pending Orders      (queue display)\n"
         << " 3. Dispatch Next Order      (dequeue + Dijkstra)\n"
         << " 4. Simulate Traffic Jam     (update weight)\n"
         << " 5. Reset Traffic            (restore base weights)\n"
         << " 6. Navigate Active Route    (DLL + Stack)\n"
         << " 7. Show Backbone Network    (Kruskal MST)\n"
         << " 8. Display City Map         (adjacency list)\n"
         << " 9. Look Up Order by ID      (BST search)\n"
         << "10. Order History            (inorder traversal)\n"
         << "11. Tree Statistics          (count + height)\n"
         << " 0. Exit\n"
         << "=============================================\n";
}

// --- Stub bodies: the skeleton links and runs as-is. Fill these in. ---------
// Each one is a menu handler; see the declarations above for what it must do.

#define TODO(name) cout << "[TODO] " << name << " not implemented yet.\n";

bool loadMap(const char* path) {
    ifstream fin(path);
    if (!fin) return false;

    char token[64];

    // ---- HUBS section ----
    fin >> token;
    while (fin && strcmp(token, "#") == 0) { fin.ignore(10000, '\n'); fin >> token; }
    if (!fin || strcmp(token, "HUBS") != 0) return false;

    int hubCount;
    fin >> hubCount;
    for (int i = 0; i < hubCount; ++i) {
        int  id;
        char name[32];
        fin >> id >> name;
        if (!fin) return false;
        city->setHubName(id, name);
    }

    // ---- EDGES section ----
    fin >> token;
    while (fin && strcmp(token, "#") == 0) { fin.ignore(10000, '\n'); fin >> token; }
    if (!fin || strcmp(token, "EDGES") != 0) return false;

    int edgeCount;
    fin >> edgeCount;

    int edgesRead = 0;
    while (edgesRead < edgeCount) {
        fin >> token;
        if (!fin) return false;
        if (strcmp(token, "#") == 0) { fin.ignore(10000, '\n'); continue; }

        // token holds the source hub id as text; convert it by hand.
        int u = 0;
        for (int i = 0; token[i] != '\0'; ++i) u = u * 10 + (token[i] - '0');

        int v, w;
        fin >> v >> w;
        if (!fin) return false;

        city->addEdge(u, v, w);
        ++edgesRead;
    }

    return true;
}

void printHeader() {
    cout << "\n  LogiRoute Kathmandu - Smart Logistics & Delivery Planner\n"
         << "  Pure DSA implementation. No STL containers.\n";
}

int readInt(const char* prompt) {
    cout << prompt;
    int x;
    if (!(cin >> x)) {
        if (cin.eof()) { cin.clear(); return 0; }   // stdin closed - exit cleanly
        cin.clear();
        cin.ignore(10000, '\n');
        return -1;
    }
    return x;
}

int readHub(const char* prompt) {
    char buf[64];
    buf[0] = '\0';
    while (true) {
        cout << prompt;
        cin.width(sizeof buf);   // bound the read - cin >> char* has no limit otherwise
        cin >> buf;
        if (!cin) {
            if (cin.eof()) { cin.clear(); return -1; }   // stdin closed (e.g. Ctrl+Z)
            cin.clear();
            cin.ignore(10000, '\n');
            continue;
        }

        bool isNumeric = (buf[0] != '\0');
        for (int i = 0; buf[i] != '\0'; ++i) {
            if (buf[i] < '0' || buf[i] > '9') { isNumeric = false; break; }
        }

        if (isNumeric) {
            int id = 0;
            for (int i = 0; buf[i] != '\0'; ++i) id = id * 10 + (buf[i] - '0');
            if (id >= 0 && id < city->vertexCount() && city->hubName(id)[0] != '\0') {
                return id;
            }
        } else {
            int id = city->findHubByName(buf);
            if (id != -1) return id;
        }

        cout << "Unknown hub \"" << buf << "\" - enter a valid hub name or id.\n";
    }
}

void placeOrder() {
    if (orderQueue->isFull()) {
        cout << "Order queue is full - dispatch some orders first.\n";
        return;
    }

    char name[50];
    cout << "Customer name: ";
    cin.width(sizeof name);   // bound the read - cin >> char* has no limit otherwise
    cin >> name;

    int src = readHub("Source hub (name or id): ");
    if (src < 0) { cout << "Input closed - order cancelled.\n"; return; }
    int dst = readHub("Destination hub (name or id): ");
    if (dst < 0) { cout << "Input closed - order cancelled.\n"; return; }

    Order o(nextOrderId, name, src, dst);
    if (orderQueue->enqueue(o)) {
        history->insert(o);
        cout << "Order " << nextOrderId << " placed: " << name
             << " (" << city->hubName(src) << " -> " << city->hubName(dst) << ")\n";
        ++nextOrderId;
    } else {
        cout << "Order queue is full.\n";
    }
}

void viewPendingOrders() {
    drawHeading("Pending Orders");
    orderQueue->display();
}

void dispatchNextOrder() {
    Order o;
    if (!orderQueue->dequeue(o)) {
        cout << "No pending orders to dispatch.\n";
        return;
    }

    int mins = 0;
    DoublyLinkedList* route = city->dijkstra(o.sourceHub, o.destHub, mins);
    if (route == nullptr) {
        cout << "No route exists from " << city->hubName(o.sourceHub)
             << " to " << city->hubName(o.destHub) << ".\n";
        return;
    }

    activeOrder = o;
    if (activeRoute != nullptr) delete activeRoute;
    activeRoute = route;
    activeRoute->resetCursor();
    cleared->clear();
    onDelivery = true;
    history->updateStatus(o.orderId, STATUS_IN_TRANSIT);

    drawHeading("Order Dispatched");
    cout << "Order " << o.orderId << " (" << o.customer << ")\n";
    drawRouteChain(*city, *activeRoute, mins);
    drawRingMap(*city, activeRoute);
}
void simulateTrafficJam() {
    int u = readHub("First hub (name or id): ");
    if (u < 0) { cout << "Input closed - cancelled.\n"; return; }
    int v = readHub("Second hub (name or id): ");
    if (v < 0) { cout << "Input closed - cancelled.\n"; return; }
    int w = readInt("New travel time (minutes): ");

    if (city->updateWeight(u, v, w)) {
        cout << "Updated " << city->hubName(u) << " <-> " << city->hubName(v)
             << " to " << w << " minutes.\n"
             << "Re-run option 3 (dispatch) to see the route change.\n";
    } else {
        cout << "No direct road between " << city->hubName(u)
             << " and " << city->hubName(v) << ".\n";
    }
}

void resetTraffic() {
    city->resetTraffic();
    cout << "Traffic reset - all roads back to free-flow times.\n";
}
void navigateRoute() {
    if (!onDelivery || activeRoute == nullptr) {
        cout << "No active delivery in progress. Dispatch an order first.\n";
        return;
    }

    bool finished = false;
    while (!finished) {
        cout << "\n-- Navigate Active Route --\n"
             << " a. Advance to next hub\n"
             << " b. Reverse to previous hub\n"
             << " c. Show route\n"
             << " d. Insert emergency pickup\n"
             << " e. Report roadblock\n"
             << " f. Finish delivery\n"
             << "Select: ";
        char ch;
        if (!(cin >> ch)) {
            cin.clear();
            cout << "Input closed - leaving navigation.\n";
            break;
        }
        if (ch >= 'A' && ch <= 'Z') ch = ch - 'A' + 'a';

        switch (ch) {
            case 'a':
                advanceDriver();
                break;

            case 'b': {
                if (activeRoute->movePrev()) {
                    int hub;
                    activeRoute->currentHub(hub);
                    cout << "Reversed to " << city->hubName(hub) << ".\n";
                } else {
                    cout << "Already at the first hub.\n";
                }
                break;
            }

            case 'c': {
                int total = 0;
                const RouteNode* n = activeRoute->headNode();
                while (n != nullptr && n->next != nullptr) {
                    int w = city->edgeWeight(n->hubId, n->next->hubId);
                    if (w > 0) total += w;
                    n = n->next;
                }
                drawRouteChain(*city, *activeRoute, total);
                drawRingMap(*city, activeRoute);
                break;
            }

            case 'd': {
                int target = readHub("Insert pickup after which hub: ");
                if (target < 0) { cout << "Input closed - cancelled.\n"; break; }
                int newHub = readHub("New hub to insert: ");
                if (newHub < 0) { cout << "Input closed - cancelled.\n"; break; }
                if (activeRoute->insertAfter(target, newHub)) {
                    cout << "Inserted " << city->hubName(newHub)
                         << " after " << city->hubName(target) << ".\n";
                } else {
                    cout << city->hubName(target) << " is not on the current route.\n";
                }
                break;
            }

            case 'e':
                handleRoadblock();
                break;

            case 'f':
                history->updateStatus(activeOrder.orderId, STATUS_DELIVERED);
                cout << "Delivery to " << city->hubName(activeOrder.destHub) << " completed.\n";
                onDelivery = false;
                finished = true;
                break;

            default:
                cout << "Invalid option.\n";
        }
    }
}

void advanceDriver() {
    int clearedHub;
    if (!activeRoute->currentHub(clearedHub)) {
        cout << "No active route.\n";
        return;
    }
    if (!activeRoute->moveNext()) {
        cout << "Already at the final hub (" << city->hubName(clearedHub) << ").\n";
        return;
    }
    cleared->push(clearedHub);

    int now;
    activeRoute->currentHub(now);
    cout << "Advanced to " << city->hubName(now) << ".\n";
}

void handleRoadblock() {
    int current;
    if (!activeRoute->currentHub(current)) {
        cout << "No active route.\n";
        return;
    }

    // The blocked road is AHEAD of the driver: current -> next.
    if (!activeRoute->moveNext()) {
        cout << "Already at the destination - nothing ahead to block.\n";
        return;
    }
    int next;
    activeRoute->currentHub(next);
    activeRoute->movePrev();   // restore cursor to current

    cout << "Roadblock ahead: " << city->hubName(current)
         << " -> " << city->hubName(next) << ".\n";
    city->removeEdge(current, next);

    // Retreat to the last cleared hub if there is one; otherwise reroute
    // from where the driver already is.
    int retreatFrom = current;
    int safeHub;
    if (cleared->pop(safeHub)) {
        cout << "Retreating to " << city->hubName(safeHub) << ".\n";
        retreatFrom = safeHub;
    } else {
        cout << "No cleared hubs to retreat to - rerouting from "
             << city->hubName(current) << ".\n";
    }

    int mins = 0;
    DoublyLinkedList* newRoute = city->dijkstra(retreatFrom, activeOrder.destHub, mins);
    if (newRoute == nullptr) {
        cout << "No alternate route exists from " << city->hubName(retreatFrom)
             << " to " << city->hubName(activeOrder.destHub) << ".\n";
        return;
    }

    delete activeRoute;
    activeRoute = newRoute;
    activeRoute->resetCursor();

    cout << "Rerouted:\n";
    drawRouteChain(*city, *activeRoute, mins);
    drawRingMap(*city, activeRoute);
}
void showBackboneNetwork() {
    drawHeading("Backbone Network (Kruskal MST)");

    Edge mst[MAX_HUBS];
    int totalCost = 0;
    int taken = city->kruskalMST(mst, totalCost);

    if (taken < city->vertexCount() - 1) {
        cout << "City map is disconnected - only " << taken
             << " edges connect the hubs found so far.\n";
        return;
    }

    for (int i = 0; i < taken; ++i) {
        cout << city->hubName(mst[i].src) << " -- " << city->hubName(mst[i].dest)
             << " (" << mst[i].weight << " min)\n";
    }
    cout << "\nTotal maintenance cost: " << totalCost
         << " min across " << taken << " edges.\n";
}

void displayCityMap() {
    drawHeading("City Road Map");
    city->display();
    drawRingMap(*city, nullptr);
}
void lookUpOrder() {
    int id = readInt("Order ID to look up: ");
    Order o;
    if (history->find(id, o)) {
        cout << "Order " << o.orderId << " - " << o.customer
             << " (" << city->hubName(o.sourceHub) << " -> " << city->hubName(o.destHub)
             << ") - " << statusName(o.status) << "\n";
    } else {
        cout << "No order with id " << id << " found.\n";
    }
}

void showOrderHistory() {
    drawHeading("Order History");
    history->displayInorder();
}

void showTreeStats() {
    drawHeading("Tree Statistics");
    history->displayStats();
}

void cleanup() {
    delete city;         city = nullptr;
    delete orderQueue;   orderQueue = nullptr;
    delete history;      history = nullptr;
    delete cleared;      cleared = nullptr;
    delete activeRoute;  activeRoute = nullptr;
}
