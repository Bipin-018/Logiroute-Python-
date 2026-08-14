# doubly_linked_list.py — Port of DoublyLinkedList.h / DoublyLinkedList.cpp
# UNIT 4 — Active route.  'current' is the driver's live position.


class RouteNode:
    """Doubly-linked node holding one hub ID."""

    def __init__(self, hub_id):
        self.hub_id = hub_id
        self.prev = None
        self.next = None

    @property
    def data(self):
        return self.hub_id

    @data.setter
    def data(self, value):
        self.hub_id = value



class DoublyLinkedList:
    """Doubly-linked list with driver cursor — same invariants as C++."""

    def __init__(self):
        self.head = None
        self.tail = None
        self.current = None   # driver cursor
        self.count = 0

    def is_empty(self):
        return self.head is None

    def size(self):
        return self.count

    def contains(self, hub_id):
        p = self.head
        while p is not None:
            if p.hub_id == hub_id:
                return True
            p = p.next
        return False

    def insert_at_end(self, hub_id):
        n = RouteNode(hub_id)
        if self.head is None:
            self.head = self.tail = n
        else:
            self.tail.next = n
            n.prev = self.tail
            self.tail = n
        self.count += 1

    def insert_at_front(self, hub_id):
        """Dijkstra builds the path backwards — each hub is prepended."""
        n = RouteNode(hub_id)
        if self.head is None:
            self.head = self.tail = n
        else:
            n.next = self.head
            self.head.prev = n
            self.head = n
        self.count += 1

    def insert_after(self, target_hub, new_hub):
        """Insert new_hub immediately after target_hub.  Returns False if target not found."""
        t = self.head
        while t is not None and t.hub_id != target_hub:
            t = t.next
        if t is None:
            return False

        n = RouteNode(new_hub)
        n.next = t.next
        n.prev = t
        if t.next is not None:
            t.next.prev = n
        else:
            self.tail = n
        t.next = n
        self.count += 1
        return True

    def delete_node(self, hub_id):
        p = self.head
        while p is not None and p.hub_id != hub_id:
            p = p.next
        if p is None:
            return False

        if p.prev is not None:
            p.prev.next = p.next
        else:
            self.head = p.next

        if p.next is not None:
            p.next.prev = p.prev
        else:
            self.tail = p.prev

        if self.current is p:
            self.current = p.next

        self.count -= 1
        return True

    # ---- Driver cursor ----

    def reset_cursor(self):
        self.current = self.head

    def current_hub(self):
        """Return the hub ID at the cursor, or None."""
        if self.current is None:
            return None
        return self.current.hub_id

    def move_next(self):
        if self.current is None or self.current.next is None:
            return False
        self.current = self.current.next
        return True

    def move_prev(self):
        if self.current is None or self.current.prev is None:
            return False
        self.current = self.current.prev
        return True

    # ---- Helpers for the GUI ----

    def get_all_hubs(self):
        """Walk head → tail and return a plain list of hub IDs."""
        result = []
        p = self.head
        while p is not None:
            result.append(p.hub_id)
            p = p.next
        return result

    def head_node(self):
        return self.head

    def get_current(self):
        return self.current

    def append(self, hub_id):
        self.insert_at_end(hub_id)

    def __iter__(self):
        p = self.head
        while p is not None:
            yield p.hub_id
            p = p.next

    def clear(self):
        self.head = None
        self.tail = None
        self.current = None
        self.count = 0
