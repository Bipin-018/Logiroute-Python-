#include "../include/Graph.h"
#include "../include/DSU.h"
#include "../include/MinHeap.h"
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
    bool foundU = false;
    for (AdjNode* p = adj[u]; p != nullptr; p = p->next) {
        if (p->dest == v) { p->weight = newW; foundU = true; break; }
    }

    bool foundV = false;
    for (AdjNode* p = adj[v]; p != nullptr; p = p->next) {
        if (p->dest == u) { p->weight = newW; foundV = true; break; }
    }

    // baseWeight is left untouched so resetTraffic() can undo this.
    return foundU && foundV;
}

bool Graph::removeEdge(int u, int v) {
    bool foundU = false;
    AdjNode* prev = nullptr;
    AdjNode* p = adj[u];
    while (p != nullptr) {
        if (p->dest == v) {
            if (prev == nullptr) adj[u] = p->next;
            else                 prev->next = p->next;
            delete p;
            foundU = true;
            break;
        }
        prev = p;
        p = p->next;
    }

    bool foundV = false;
    prev = nullptr;
    p = adj[v];
    while (p != nullptr) {
        if (p->dest == u) {
            if (prev == nullptr) adj[v] = p->next;
            else                 prev->next = p->next;
            delete p;
            foundV = true;
            break;
        }
        prev = p;
        p = p->next;
    }

    return foundU && foundV;
}

void Graph::resetTraffic() {
    for (int i = 0; i < V; ++i) {
        for (AdjNode* p = adj[i]; p != nullptr; p = p->next) {
            p->weight = p->baseWeight;
        }
    }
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
    int*  dist   = new int[V];
    int*  parent = new int[V];
    bool* done   = new bool[V];
    for (int i = 0; i < V; ++i) {
        dist[i]   = INT_MAX;
        parent[i] = -1;
        done[i]   = false;
    }
    dist[src] = 0;

    // One heap entry per vertex, keyed on dist[]. extractMin() replaces the
    // old linear scan; decreaseKey() keeps the heap in sync after a relax.
    MinHeap heap(V);
    for (int i = 0; i < V; ++i) heap.insert(i, dist[i]);

    while (!heap.isEmpty()) {
        HeapItem top;
        heap.extractMin(top);
        int u = top.vertex;

        if (dist[u] == INT_MAX) break;   // remaining vertices are unreachable
        if (u == dest) break;            // shortest path to dest is finalised

        done[u] = true;

        // d. Relax every neighbour of u.
        for (AdjNode* p = adj[u]; p != nullptr; p = p->next) {
            if (!done[p->dest] && dist[u] != INT_MAX &&
                dist[u] + p->weight < dist[p->dest]) {
                dist[p->dest]   = dist[u] + p->weight;
                parent[p->dest] = u;
                heap.decreaseKey(p->dest, dist[p->dest]);
            }
        }
    }

    if (dist[dest] == INT_MAX) {
        delete[] dist;
        delete[] parent;
        delete[] done;
        return nullptr;
    }

    totalTime = dist[dest];

    // Walk parent[] backwards from dest to src, inserting each hub at the
    // FRONT so the list emerges in src -> dest order.
    DoublyLinkedList* path = new DoublyLinkedList();
    for (int v = dest; v != -1; v = parent[v]) {
        path->insertAtFront(v);
    }

    delete[] dist;
    delete[] parent;
    delete[] done;

    return path;
}

// --------------------------------------------------------- Kruskal ---------
int Graph::collectEdges(Edge* out) const {
    int count = 0;
    for (int u = 0; u < V; ++u) {
        for (AdjNode* p = adj[u]; p != nullptr; p = p->next) {
            // u < dest stops every undirected edge being recorded twice.
            if (u < p->dest) {
                out[count].src    = u;
                out[count].dest   = p->dest;
                out[count].weight = p->weight;
                ++count;
            }
        }
    }
    return count;
}

void Graph::merge(Edge* e, int left, int mid, int right) {
    int size = right - left + 1;
    Edge* temp = new Edge[size];

    int i = left, j = mid + 1, k = 0;
    while (i <= mid && j <= right) {
        if (e[i].weight <= e[j].weight) temp[k++] = e[i++];
        else                            temp[k++] = e[j++];
    }
    while (i <= mid)  temp[k++] = e[i++];
    while (j <= right) temp[k++] = e[j++];

    for (int x = 0; x < size; ++x) e[left + x] = temp[x];
    delete[] temp;
}

void Graph::mergeSort(Edge* e, int left, int right) {
    if (left >= right) return;
    int mid = left + (right - left) / 2;
    mergeSort(e, left, mid);
    mergeSort(e, mid + 1, right);
    merge(e, left, mid, right);
}

int Graph::kruskalMST(Edge* out, int& totalCost) {
    Edge* all = new Edge[V * V];
    int m = collectEdges(all);
    mergeSort(all, 0, m - 1);

    DSU dsu(V);
    totalCost = 0;
    int taken = 0;
    for (int i = 0; i < m && taken < V - 1; ++i) {
        if (dsu.unionSet(all[i].src, all[i].dest)) {
            out[taken++] = all[i];
            totalCost += all[i].weight;
        }
    }

    delete[] all;
    return taken;   // taken < V-1 means the graph is disconnected
}
