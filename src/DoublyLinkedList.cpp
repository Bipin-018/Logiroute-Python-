#include "../include/DoublyLinkedList.h"
#include <iostream>
using namespace std;

DoublyLinkedList::DoublyLinkedList()
    : head(nullptr), tail(nullptr), current(nullptr), count(0) {}

DoublyLinkedList::~DoublyLinkedList() { clear(); }

bool DoublyLinkedList::isEmpty() const { return head == nullptr; }
int  DoublyLinkedList::size()    const { return count; }

bool DoublyLinkedList::contains(int hubId) const {
    // TODO: walk head -> tail, return true on match. O(n).
    (void)hubId;
    return false;
}

void DoublyLinkedList::insertAtEnd(int hubId) {
    // TODO: new node; if empty head=tail=n; else tail->next=n, n->prev=tail, tail=n.
    (void)hubId;
}

void DoublyLinkedList::insertAtFront(int hubId) {
    // TODO: mirror of insertAtEnd. Dijkstra reconstructs dest->src, so it
    //       pushes each parent to the FRONT and the list comes out in order.
    (void)hubId;
}

bool DoublyLinkedList::insertAfter(int targetHub, int newHub) {
    // TODO: O(n) scan for targetHub, then O(1) splice:
    //       n->next = t->next; n->prev = t; if (t->next) t->next->prev = n;
    //       else tail = n; t->next = n;
    //       ORDER MATTERS — rewire n before you clobber t->next.
    (void)targetHub; (void)newHub;
    return false;
}

bool DoublyLinkedList::deleteNode(int hubId) {
    // TODO: find, relink prev/next, patch head/tail/current if they pointed at it.
    (void)hubId;
    return false;
}

void DoublyLinkedList::resetCursor() { current = head; }

bool DoublyLinkedList::currentHub(int& out) const {
    (void)out;
    return false;   // TODO
}

bool DoublyLinkedList::moveNext() {
    // TODO: if (!current || !current->next) return false; current = current->next;
    return false;
}

bool DoublyLinkedList::movePrev() {
    // TODO: the O(1) that justifies the whole structure.
    return false;
}

void DoublyLinkedList::traverseForward()  const { /* TODO: head -> tail, mark current with [*] */ }
void DoublyLinkedList::traverseBackward() const { /* TODO: tail -> head */ }

void DoublyLinkedList::clear() {
    // TODO: walk with a temp pointer, delete as you go. Never delete then deref.
}
