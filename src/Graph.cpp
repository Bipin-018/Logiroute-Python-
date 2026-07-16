#include "../include/Graph.h"
#include "../include/DSU.h"
// #include "../include/MinHeap.h"   <-- uncomment in Stage 9
#include <iostream>
#include <cstring>
#include <climits>
using namespace std;

// ------------------------------------------------------- ctor / dtor -------
Graph::Graph(int vertices) : V(vertices) {
    adj   = new AdjNode*[V];
    names = new char*[V];
    for (int i = 0; i < V; ++i) {
        adj[i]   = nullptr;
        names[i] = new char[32];
        names[i][0] = '\0';
    }
}

Graph::~Graph() {
    // Free every adjacency-list node first, then the name strings, then the
    // two top-level arrays. Order matters: once adj/names are gone we have
    // no way to reach the nodes or strings they pointed to.
    for (int i = 0; i < V; ++i) {
        AdjNode* p = adj[i];
        while (p != nullptr) {
            AdjNode* next = p->next;
            delete p;
            p = next;
        }
        delete[] names[i];
    }
    delete[] adj;
    delete[] names;
}

// ------------------------------------------------------- basic ops ---------
void Graph::setHubName(int v, const char* name) {
    strncpy(names[v], name, 31);
    names[v][31] = '\0';
}
const char* Graph::hubName(int v) const { return names[v]; }
int Graph::vertexCount() const { return V; }

int Graph::findHubByName(const char* name) const {
    for (int i = 0; i < V; ++i) {
        if (strcmp(names[i], name) == 0) return i;
    }
    return -1;
}

int Graph::edgeWeight(int u, int v) const {
    for (AdjNode* p = adj[u]; p != nullptr; p = p->next) {
        if (p->dest == v) return p->weight;
    }
    return -1;
}

void Graph::addEdge(int u, int v, int w) {
    // Undirected -> insert a node at the head of BOTH adjacency lists.
    AdjNode* nodeForU = new AdjNode(v, w);
    nodeForU->next = adj[u];
    adj[u] = nodeForU;

    AdjNode* nodeForV = new AdjNode(u, w);
    nodeForV->next = adj[v];
    adj[v] = nodeForV;
}

bool Graph::updateWeight(int u, int v, int newW) {
    // TODO: walk adj[u] for dest==v, set weight; walk adj[v] for dest==u, set weight.
    //       Both directions, or the graph silently becomes directed. Leave
    //       baseWeight untouched so resetTraffic() can undo this.
    (void)u; (void)v; (void)newW;
    return false;
}

bool Graph::removeEdge(int u, int v) {
    // TODO: unlink + delete from both lists. Handle the head-node case.
    (void)u; (void)v;
    return false;
}

void Graph::resetTraffic() {
    // TODO: every node in every list: weight = baseWeight.
}

void Graph::display() const {
    for (int v = 0; v < V; ++v) {
        if (names[v][0] == '\0') continue;   // unused hub slot, skip

        cout << names[v];
        for (AdjNode* p = adj[v]; p != nullptr; p = p->next) {
            cout << " -> " << names[p->dest] << "(" << p->weight << ")";
        }
        cout << "\n";
    }
}

// -------------------------------------------------------- Dijkstra ---------
// Single source, single destination, non-negative weights.
// O((V + E) log V) with the binary heap.
DoublyLinkedList* Graph::dijkstra(int src, int dest, int& totalTime) {
    (void)src; (void)dest; (void)totalTime;

    // TODO:
    //  1. int* dist   = new int[V];   fill every entry with INT_MAX; dist[src] = 0
    //     int* parent = new int[V];   fill every entry with -1
    //     bool* done  = new bool[V];  fill every entry with false
    //
    //  2. Repeat V times:
    //       a. LINEAR SCAN: loop over all vertices, pick the one with the
    //          smallest dist[] that is not yet done[]. Call it u.
    //          If none found (all remaining are INT_MAX), break — rest unreachable.
    //       b. If u == dest, break. We have the answer.
    //       c. done[u] = true
    //       d. For each neighbour: for (AdjNode* p = adj[u]; p; p = p->next)
    //             if (!done[p->dest] && dist[u] != INT_MAX &&
    //                 dist[u] + p->weight < dist[p->dest]) {
    //                 dist[p->dest]   = dist[u] + p->weight;   // relax
    //                 parent[p->dest] = u;
    //             }
    //
    //  3. If dist[dest] == INT_MAX -> delete the arrays, return nullptr (unreachable)
    //
    //  4. totalTime = dist[dest]
    //
    //  5. Build the route: walk parent[] backwards from dest to src, calling
    //     insertAtFront() on a new DoublyLinkedList for each hub. Because you
    //     walk backwards and insert at the FRONT, the list emerges in the
    //     correct src -> dest order.
    //
    //  6. delete[] dist; delete[] parent; delete[] done;
    //     Return the list. The CALLER now owns it and must delete it.
    //
    //  Complexity: the linear scan makes this O(V^2).
    //
    //  STAGE 9 replaces step 2a with a MinHeap, lowering this to O((V+E) log V).
    //  Get the linear-scan version CORRECT first. Do not attempt both at once.

    return nullptr;
}

// --------------------------------------------------------- Kruskal ---------
int Graph::collectEdges(Edge* out) const {
    (void)out;
    // TODO: for each u, for each AdjNode p in adj[u]: if (u < p->dest) record it.
    //       The u < dest guard is what stops every undirected edge being counted twice.
    return 0;
}

void Graph::merge(Edge* e, int left, int mid, int right) {
    (void)e; (void)left; (void)mid; (void)right;
    // TODO: standard merge into a temp buffer, compare on .weight, copy back.
}

void Graph::mergeSort(Edge* e, int left, int right) {
    (void)e; (void)left; (void)right;
    // TODO: if (left >= right) return; mid = left + (right-left)/2;
    //       recurse both halves; merge. O(E log E), and it's yours, not std::sort's.
}

int Graph::kruskalMST(Edge* out, int& totalCost) {
    (void)out; (void)totalCost;

    // TODO:
    //  1. Edge* all = new Edge[V * V]; int m = collectEdges(all);
    //  2. mergeSort(all, 0, m - 1);
    //  3. DSU dsu(V); totalCost = 0; int taken = 0;
    //  4. for (i = 0; i < m && taken < V - 1; ++i)
    //         if (dsu.unionSet(all[i].src, all[i].dest))
    //             out[taken++] = all[i], totalCost += all[i].weight;
    //  5. delete[] all; return taken;
    //     taken < V-1 means the graph is disconnected — say so rather than
    //     printing a wrong "backbone".

    return 0;
}
