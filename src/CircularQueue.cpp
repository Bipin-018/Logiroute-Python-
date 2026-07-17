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
    if (isFull()) return false;
    rear = (rear + 1) % capacity;
    arr[rear] = o;
    ++count;
    return true;
}

bool CircularQueue::dequeue(Order& out) {
    if (isEmpty()) return false;
    out = arr[front];
    front = (front + 1) % capacity;
    --count;
    return true;
}

bool CircularQueue::peek(Order& out) const {
    if (isEmpty()) return false;
    out = arr[front];
    return true;
}

void CircularQueue::display() const {
    // Iterate by count, NOT front..rear -- rear may have wrapped below front.
    if (count == 0) {
        cout << "(no pending orders)\n";
        return;
    }
    cout.setf(ios::left);
    cout.width(7);  cout << "ID";
    cout.width(20); cout << "Customer";
    cout.width(5);  cout << "Src";
    cout.width(5);  cout << "Dst";
    cout << "Status\n";
    for (int i = 0; i < count; ++i) {
        const Order& o = arr[(front + i) % capacity];
        cout.width(7);  cout << o.orderId;
        cout.width(20); cout << o.customer;
        cout.width(5);  cout << o.sourceHub;
        cout.width(5);  cout << o.destHub;
        cout << statusName(o.status) << "\n";
    }
}
