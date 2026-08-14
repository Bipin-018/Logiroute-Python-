# circular_queue.py — Port of CircularQueue.h / CircularQueue.cpp
# UNIT 3 — Bounded FIFO buffer with wraparound.  All ops O(1).
# Uses an explicit 'count' rather than sacrificing a slot.

from order import Order, status_name


class CircularQueue:
    """Fixed-capacity circular queue — same front/rear/count invariants as C++."""

    def __init__(self, capacity=20):
        self.arr = [None] * capacity   # fixed-size array of Order slots
        self.capacity = capacity
        self.front = 0
        self.rear = -1
        self.count = 0

    def is_empty(self):
        return self.count == 0

    def is_full(self):
        return self.count == self.capacity

    def size(self):
        return self.count

    def enqueue(self, order):
        """Append an Order at the rear.  Returns False if full."""
        if self.is_full():
            return False
        self.rear = (self.rear + 1) % self.capacity
        self.arr[self.rear] = order
        self.count += 1
        return True

    def dequeue(self):
        """Remove and return the front Order, or None if empty."""
        if self.is_empty():
            return None
        out = self.arr[self.front]
        self.front = (self.front + 1) % self.capacity
        self.count -= 1
        return out

    def peek(self):
        """Look at the front Order without removing, or None."""
        if self.is_empty():
            return None
        return self.arr[self.front]

    def get_all(self):
        """Walk front → rear using modulo, return a plain list (for display)."""
        result = []
        for i in range(self.count):
            result.append(self.arr[(self.front + i) % self.capacity])
        return result
