#ifndef DOUBLYLINKEDLIST_H
#define DOUBLYLINKEDLIST_H

// UNIT 4 — Active route. 'current' is the driver's live position.
struct RouteNode {
    int        hubId;
    RouteNode* prev;
    RouteNode* next;
    RouteNode(int id) : hubId(id), prev(nullptr), next(nullptr) {}
};

class DoublyLinkedList {
private:
    RouteNode* head;
    RouteNode* tail;
    RouteNode* current;              // driver cursor
    int        count;

public:
    DoublyLinkedList();
    ~DoublyLinkedList();

    bool isEmpty() const;
    int  size()    const;
    bool contains(int hubId) const;   // used by the route map display

    void insertAtEnd(int hubId);
    void insertAtFront(int hubId);            // Dijkstra builds path backwards
    bool insertAfter(int targetHub, int newHub);   // emergency pickup
    bool deleteNode(int hubId);

    // Driver cursor
    void resetCursor();                       // current = head
    bool currentHub(int& out) const;
    bool moveNext();                          // false at tail
    bool movePrev();                          // false at head

    void traverseForward()  const;
    void traverseBackward() const;
    void clear();

    // Read-only iteration, for display code (MapView). Walk with node->next.
    const RouteNode* headNode() const { return head; }
};

#endif
