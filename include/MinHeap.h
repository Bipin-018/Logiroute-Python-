#ifndef MINHEAP_H
#define MINHEAP_H

// Priority queue for Dijkstra. Array-backed binary heap keyed on distance.
// 'pos[v]' maps vertex -> heap index so decreaseKey is O(log V).
struct HeapItem {
    int vertex;
    int dist;
};

class MinHeap {
private:
    HeapItem* arr;
    int*      pos;
    int       capacity;
    int       count;

    void swapItems(int i, int j);    // must also update pos[]
    void heapifyUp(int i);
    void heapifyDown(int i);

public:
    MinHeap(int cap);
    ~MinHeap();

    bool isEmpty() const;
    bool contains(int vertex) const;

    void insert(int vertex, int dist);
    bool extractMin(HeapItem& out);
    void decreaseKey(int vertex, int newDist);
};

#endif
