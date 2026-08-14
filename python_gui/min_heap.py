# min_heap.py — Port of MinHeap.h / MinHeap.cpp
# Priority queue for Dijkstra.  Array-backed binary heap keyed on distance.
# 'pos[v]' maps vertex -> heap index so decreaseKey is O(log V).


class HeapItem:
    """One slot in the heap array."""

    def __init__(self, vertex=0, dist=0):
        self.vertex = vertex
        self.dist = dist


class MinHeap:
    """Binary min-heap with pos[] mirror — same invariants as C++."""

    def __init__(self, capacity):
        self.arr = [None] * capacity
        self.pos = [-1] * capacity        # -1 = vertex not in heap
        self.capacity = capacity
        self.count = 0

    def is_empty(self):
        return self.count == 0

    def contains(self, vertex):
        return self.pos[vertex] != -1

    def _swap_items(self, i, j):
        """Swap two heap slots AND update pos[] to match."""
        self.arr[i], self.arr[j] = self.arr[j], self.arr[i]
        self.pos[self.arr[i].vertex] = i
        self.pos[self.arr[j].vertex] = j

    def _heapify_up(self, i):
        while i > 0 and self.arr[i].dist < self.arr[(i - 1) // 2].dist:
            self._swap_items(i, (i - 1) // 2)
            i = (i - 1) // 2

    def _heapify_down(self, i):
        while True:
            left = 2 * i + 1
            right = 2 * i + 2
            smallest = i
            if left < self.count and self.arr[left].dist < self.arr[smallest].dist:
                smallest = left
            if right < self.count and self.arr[right].dist < self.arr[smallest].dist:
                smallest = right
            if smallest == i:
                break
            self._swap_items(i, smallest)
            i = smallest

    def insert(self, vertex, dist):
        self.arr[self.count] = HeapItem(vertex, dist)
        self.pos[vertex] = self.count
        self.count += 1
        self._heapify_up(self.count - 1)

    def extract_min(self):
        """Remove and return the smallest HeapItem, or None."""
        if self.is_empty():
            return None
        out = self.arr[0]
        self.pos[out.vertex] = -1

        self.arr[0] = self.arr[self.count - 1]
        self.count -= 1
        if self.count > 0:
            self.pos[self.arr[0].vertex] = 0
            self._heapify_down(0)
        return out

    def decrease_key(self, vertex, new_dist):
        i = self.pos[vertex]
        self.arr[i].dist = new_dist
        self._heapify_up(i)
