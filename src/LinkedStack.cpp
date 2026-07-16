#include "../include/LinkedStack.h"
#include <iostream>
using namespace std;

LinkedStack::LinkedStack() : topPtr(nullptr), count(0) {}
LinkedStack::~LinkedStack() { clear(); }

bool LinkedStack::isEmpty() const { return topPtr == nullptr; }
int  LinkedStack::size()    const { return count; }

void LinkedStack::push(int hubId) {
    // TODO: n = new StackNode(hubId); n->next = topPtr; topPtr = n; ++count;
    (void)hubId;
}

bool LinkedStack::pop(int& out) {
    // TODO: if empty -> false. Save topPtr, out = topPtr->hubId,
    //       topPtr = topPtr->next, delete old, --count.
    (void)out;
    return false;
}

bool LinkedStack::top(int& out) const {
    (void)out;
    return false;   // TODO
}

void LinkedStack::display() const {
    // TODO: walk topPtr -> nullptr, printing "hub <- hub <- ..."
}

void LinkedStack::clear() {
    // TODO: pop-and-delete until empty. This is what makes the dtor leak-free.
}
