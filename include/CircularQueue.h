#ifndef CIRCULARQUEUE_H
#define CIRCULARQUEUE_H

#include "Order.h"

// UNIT 3 — Bounded FIFO buffer with wraparound. All ops O(1).
// Uses an explicit 'count' rather than sacrificing a slot.
class CircularQueue {
private:
    Order* arr;        // heap array of capacity slots
    int    capacity;
    int    front;
    int    rear;
    int    count;

public:
    CircularQueue(int cap = 20);
    ~CircularQueue();

    bool  isEmpty() const;
    bool  isFull()  const;
    int   size()    const;

    bool  enqueue(const Order& o);   // false if full
    bool  dequeue(Order& out);       // false if empty; result via out-param
    bool  peek(Order& out) const;
    void  display() const;           // walk front..rear using modulo
};

#endif
