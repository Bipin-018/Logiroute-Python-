#include "../include/DoublyLinkedList.h"
#include <iostream>
using namespace std;

DoublyLinkedList::DoublyLinkedList()
    : head(nullptr), tail(nullptr), current(nullptr), count(0) {}

DoublyLinkedList::~DoublyLinkedList() { clear(); }

bool DoublyLinkedList::isEmpty() const { return head == nullptr; }
int  DoublyLinkedList::size()    const { return count; }

bool DoublyLinkedList::contains(int hubId) const {
    for (RouteNode* p = head; p != nullptr; p = p->next) {
        if (p->hubId == hubId) return true;
    }
    return false;
}

void DoublyLinkedList::insertAtEnd(int hubId) {
    RouteNode* n = new RouteNode(hubId);
    if (head == nullptr) {
        head = tail = n;
    } else {
        tail->next = n;
        n->prev = tail;
        tail = n;
    }
    ++count;
}

void DoublyLinkedList::insertAtFront(int hubId) {
    RouteNode* n = new RouteNode(hubId);
    if (head == nullptr) {
        head = tail = n;
    } else {
        n->next = head;
        head->prev = n;
        head = n;
    }
    ++count;
}

bool DoublyLinkedList::insertAfter(int targetHub, int newHub) {
    RouteNode* t = head;
    while (t != nullptr && t->hubId != targetHub) t = t->next;
    if (t == nullptr) return false;   // target not found

    RouteNode* n = new RouteNode(newHub);
    n->next = t->next;
    n->prev = t;
    if (t->next != nullptr) {
        t->next->prev = n;
    } else {
        tail = n;
    }
    t->next = n;
    ++count;
    return true;
}

bool DoublyLinkedList::deleteNode(int hubId) {
    RouteNode* p = head;
    while (p != nullptr && p->hubId != hubId) p = p->next;
    if (p == nullptr) return false;   // not found

    if (p->prev != nullptr) p->prev->next = p->next;
    else head = p->next;

    if (p->next != nullptr) p->next->prev = p->prev;
    else tail = p->prev;

    if (current == p) current = p->next;

    delete p;
    --count;
    return true;
}

void DoublyLinkedList::resetCursor() { current = head; }

bool DoublyLinkedList::currentHub(int& out) const {
    if (current == nullptr) return false;
    out = current->hubId;
    return true;
}

bool DoublyLinkedList::moveNext() {
    if (current == nullptr || current->next == nullptr) return false;
    current = current->next;
    return true;
}

bool DoublyLinkedList::movePrev() {
    if (current == nullptr || current->prev == nullptr) return false;
    current = current->prev;
    return true;
}

void DoublyLinkedList::traverseForward() const {
    for (RouteNode* p = head; p != nullptr; p = p->next) {
        if (p == current) cout << "[" << p->hubId << "]";
        else               cout << p->hubId;
        if (p->next != nullptr) cout << " -> ";
    }
    cout << "\n";
}

void DoublyLinkedList::traverseBackward() const {
    for (RouteNode* p = tail; p != nullptr; p = p->prev) {
        if (p == current) cout << "[" << p->hubId << "]";
        else               cout << p->hubId;
        if (p->prev != nullptr) cout << " -> ";
    }
    cout << "\n";
}

void DoublyLinkedList::clear() {
    RouteNode* p = head;
    while (p != nullptr) {
        RouteNode* next = p->next;
        delete p;
        p = next;
    }
    head = tail = current = nullptr;
    count = 0;
}
