#include "../include/LinkedStack.h"
#include <iostream>
using namespace std;

LinkedStack::LinkedStack() : topPtr(nullptr), count(0) {}
LinkedStack::~LinkedStack() { clear(); }

bool LinkedStack::isEmpty() const { return topPtr == nullptr; }
int  LinkedStack::size()    const { return count; }

void LinkedStack::push(int hubId) {
    StackNode* n = new StackNode(hubId);
    n->next = topPtr;
    topPtr = n;
    ++count;
}

bool LinkedStack::pop(int& out) {
    if (isEmpty()) return false;
    StackNode* old = topPtr;
    out = old->hubId;
    topPtr = old->next;
    delete old;
    --count;
    return true;
}

bool LinkedStack::top(int& out) const {
    if (isEmpty()) return false;
    out = topPtr->hubId;
    return true;
}

void LinkedStack::display() const {
    if (isEmpty()) { cout << "(empty)\n"; return; }
    for (StackNode* p = topPtr; p != nullptr; p = p->next) {
        cout << p->hubId;
        if (p->next != nullptr) cout << " <- ";
    }
    cout << "\n";
}

void LinkedStack::clear() {
    while (topPtr != nullptr) {
        StackNode* next = topPtr->next;
        delete topPtr;
        topPtr = next;
    }
    count = 0;
}
