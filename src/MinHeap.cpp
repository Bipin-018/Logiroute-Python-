#include "../include/MinHeap.h"

MinHeap::MinHeap(int cap)
    : arr(new HeapItem[cap]), pos(new int[cap]), capacity(cap), count(0) {
    for (int i = 0; i < cap; ++i) pos[i] = -1;   // -1 = not in heap
}

MinHeap::~MinHeap() { delete[] arr; delete[] pos; }

bool MinHeap::isEmpty() const { return count == 0; }

bool MinHeap::contains(int vertex) const {
    (void)vertex;
    return false;   // TODO: pos[vertex] != -1
}

void MinHeap::swapItems(int i, int j) {
    // TODO: swap arr[i]/arr[j] AND update pos[arr[i].vertex], pos[arr[j].vertex].
    //       Forgetting the pos[] update is the classic bug here.
    (void)i; (void)j;
}

void MinHeap::heapifyUp(int i) {
    // TODO: while (i > 0 && arr[i].dist < arr[(i-1)/2].dist) swap, i = parent.
    (void)i;
}

void MinHeap::heapifyDown(int i) {
    // TODO: compare with children 2i+1, 2i+2; swap with smaller; recurse.
    (void)i;
}

void MinHeap::insert(int vertex, int dist) {
    (void)vertex; (void)dist;   // TODO: place at count, pos[vertex]=count, ++count, heapifyUp
}

bool MinHeap::extractMin(HeapItem& out) {
    // TODO: out = arr[0]; move arr[count-1] to 0; pos[out.vertex] = -1;
    //       --count; heapifyDown(0).
    (void)out;
    return false;
}

void MinHeap::decreaseKey(int vertex, int newDist) {
    // TODO: i = pos[vertex]; arr[i].dist = newDist; heapifyUp(i).
    (void)vertex; (void)newDist;
}
