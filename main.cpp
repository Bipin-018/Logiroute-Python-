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
        cout << "[warn] map file not found - using built-in defaults\n";
        city->setHubName(0, "Ratnapark");
        city->setHubName(1, "Kalanki");
        city->setHubName(2, "Koteshwor");
        city->setHubName(3, "Balaju");
        city->setHubName(4, "Chabahil");
        city->addEdge(0, 1, 5);
        city->addEdge(1, 2, 8);
        city->addEdge(2, 3, 6);
        city->addEdge(3, 4, 7);
        city->addEdge(4, 0, 4);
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
    // TODO: read "HUBS n", then n lines of "id name" -> city->setHubName()
    //       read "EDGES m", then m lines of "u v w"  -> city->addEdge()
    //       Skip blank lines and lines starting with '#'.
    return false;
}

void printHeader() {
    cout << "\n  LogiRoute Kathmandu - Smart Logistics & Delivery Planner\n"
         << "  Pure DSA implementation. No STL containers.\n";
}

int readInt(const char* prompt) {
    cout << prompt;
    int x;
    if (!(cin >> x)) { cin.clear(); cin.ignore(10000, '\n'); return -1; }
    return x;
}

int readHub(const char* prompt) { TODO("readHub"); (void)prompt; return -1; }

void placeOrder()          { TODO("placeOrder"); }
void viewPendingOrders()   { TODO("viewPendingOrders"); }
void dispatchNextOrder()   { TODO("dispatchNextOrder"); }
void simulateTrafficJam()  { TODO("simulateTrafficJam"); }
void resetTraffic()        { TODO("resetTraffic"); }
void navigateRoute()       { TODO("navigateRoute"); }
void advanceDriver()       { TODO("advanceDriver"); }
void handleRoadblock()     { TODO("handleRoadblock"); }
void showBackboneNetwork() { TODO("showBackboneNetwork"); }

void displayCityMap() {
    drawHeading("City Road Map");
    city->display();
    drawRingMap(*city, nullptr);
}
void lookUpOrder()         { TODO("lookUpOrder"); }
void showOrderHistory()    { TODO("showOrderHistory"); }
void showTreeStats()       { TODO("showTreeStats"); }

void cleanup() {
    delete city;         city = nullptr;
    delete orderQueue;   orderQueue = nullptr;
    delete history;      history = nullptr;
    delete cleared;      cleared = nullptr;
    delete activeRoute;  activeRoute = nullptr;
}
