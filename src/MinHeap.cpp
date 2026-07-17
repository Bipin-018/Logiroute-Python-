#include "../include/MinHeap.h"

MinHeap::MinHeap(int cap)
    : arr(new HeapItem[cap]), pos(new int[cap]), capacity(cap), count(0) {
    for (int i = 0; i < cap; ++i) pos[i] = -1;   // -1 = not in heap
}

MinHeap::~MinHeap() { delete[] arr; delete[] pos; }

bool MinHeap::isEmpty() const { return count == 0; }

bool MinHeap::contains(int vertex) const {
    return pos[vertex] != -1;
}

void MinHeap::swapItems(int i, int j) {
    HeapItem temp = arr[i];
    arr[i] = arr[j];
    arr[j] = temp;
    // The whole point of pos[] is that it tracks where each vertex now
    // lives; swap the items and forget this and decreaseKey silently
    // edits the wrong slot.
    pos[arr[i].vertex] = i;
    pos[arr[j].vertex] = j;
}

void MinHeap::heapifyUp(int i) {
    while (i > 0 && arr[i].dist < arr[(i - 1) / 2].dist) {
        swapItems(i, (i - 1) / 2);
        i = (i - 1) / 2;
    }
}

void MinHeap::heapifyDown(int i) {
    while (true) {
        int left     = 2 * i + 1;
        int right    = 2 * i + 2;
        int smallest = i;
        if (left  < count && arr[left].dist  < arr[smallest].dist) smallest = left;
        if (right < count && arr[right].dist < arr[smallest].dist) smallest = right;
        if (smallest == i) break;
        swapItems(i, smallest);
        i = smallest;
    }
}

void MinHeap::insert(int vertex, int dist) {
    arr[count].vertex = vertex;
    arr[count].dist   = dist;
    pos[vertex] = count;
    ++count;
    heapifyUp(count - 1);
}

bool MinHeap::extractMin(HeapItem& out) {
    if (isEmpty()) return false;

    out = arr[0];
    pos[out.vertex] = -1;

    arr[0] = arr[count - 1];
    --count;
    if (count > 0) {
        pos[arr[0].vertex] = 0;
        heapifyDown(0);
    }
    return true;
}

void MinHeap::decreaseKey(int vertex, int newDist) {
    int i = pos[vertex];
    arr[i].dist = newDist;
    heapifyUp(i);
}
