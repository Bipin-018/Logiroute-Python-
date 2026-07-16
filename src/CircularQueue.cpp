#include "../include/CircularQueue.h"
#include <iostream>
using namespace std;

CircularQueue::CircularQueue(int cap)
    : arr(new Order[cap]), capacity(cap), front(0), rear(-1), count(0) {}

CircularQueue::~CircularQueue() { delete[] arr; }

bool CircularQueue::isEmpty() const { return count == 0; }
bool CircularQueue::isFull()  const { return count == capacity; }
int  CircularQueue::size()    const { return count; }

bool CircularQueue::enqueue(const Order& o) {
    // TODO: if full -> false.
    //       rear = (rear + 1) % capacity;  arr[rear] = o;  ++count;
    (void)o;
    return false;
}

bool CircularQueue::dequeue(Order& out) {
    // TODO: if empty -> false.
    //       out = arr[front];  front = (front + 1) % capacity;  --count;
    (void)out;
    return false;
}

bool CircularQueue::peek(Order& out) const {
    // TODO: if empty -> false; else out = arr[front].
    (void)out;
    return false;
}

void CircularQueue::display() const {
    // TODO: for (i = 0; i < count; ++i) print arr[(front + i) % capacity]
    //       Note: iterate by count, NOT front..rear — rear may wrap below front.
}
