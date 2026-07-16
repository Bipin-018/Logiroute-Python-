#ifndef GRAPH_H
#define GRAPH_H

#include "DoublyLinkedList.h"

// UNIT 6 — Weighted undirected graph, adjacency list representation.
struct AdjNode {
    int      dest;
    int      weight;       // live travel time (minutes)
    int      baseWeight;   // free-flow, for resetTraffic()
    AdjNode* next;
    AdjNode(int d, int w) : dest(d), weight(w), baseWeight(w), next(nullptr) {}
};

struct Edge {              // flat list for Kruskal
    int src, dest, weight;
};

class Graph {
private:
    AdjNode** adj;         // array of list heads, one per hub
    char**    names;       // hub names, parallel array
    int       V;

    void mergeSort(Edge* e, int left, int right);   // no std::sort allowed
    void merge(Edge* e, int left, int mid, int right);

public:
    Graph(int vertices);
    ~Graph();                                  // free every adj node + names

    void        setHubName(int v, const char* name);
    const char* hubName(int v) const;
    int         vertexCount() const;
    int         findHubByName(const char* name) const;   // -1 if absent

    int  edgeWeight(int u, int v) const;       // -1 if no such road
    void addEdge(int u, int v, int w);         // inserts into BOTH lists
    bool updateWeight(int u, int v, int newW); // traffic jam; both directions
    bool removeEdge(int u, int v);             // roadblock
    void resetTraffic();                       // weight = baseWeight everywhere
    void display() const;

    // Returns nullptr if unreachable. Caller owns the returned list.
    DoublyLinkedList* dijkstra(int src, int dest, int& totalTime);

    // Fills out[] with V-1 edges. Returns edge count; totalCost by ref.
    int kruskalMST(Edge* out, int& totalCost);

private:
    int  collectEdges(Edge* out) const;        // each undirected edge once (u<v)
};

#endif
