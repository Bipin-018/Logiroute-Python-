#ifndef LINKEDSTACK_H
#define LINKEDSTACK_H

// UNIT 2 — Unbounded LIFO of cleared hub IDs. Push/pop O(1).
struct StackNode {
    int        hubId;
    StackNode* next;
    StackNode(int id) : hubId(id), next(nullptr) {}
};

class LinkedStack {
private:
    StackNode* topPtr;
    int        count;

public:
    LinkedStack();
    ~LinkedStack();                  // must free every node

    bool isEmpty() const;
    int  size()    const;

    void push(int hubId);
    bool pop(int& out);              // false if empty
    bool top(int& out) const;
    void display() const;            // top -> bottom
    void clear();
};

#endif
