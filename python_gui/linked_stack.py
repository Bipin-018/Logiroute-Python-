# linked_stack.py — Port of LinkedStack.h / LinkedStack.cpp
# UNIT 2 — Unbounded LIFO of cleared hub IDs.  Push/pop O(1).


class StackNode:
    """Singly-linked node holding one hub ID."""

    def __init__(self, hub_id):
        self.hub_id = hub_id
        self.next = None


class LinkedStack:
    """Singly-linked stack — same node-and-pointer logic as the C++ version."""

    def __init__(self):
        self.top_ptr = None
        self.count = 0

    def is_empty(self):
        return self.top_ptr is None

    def size(self):
        return self.count

    def push(self, hub_id):
        n = StackNode(hub_id)
        n.next = self.top_ptr
        self.top_ptr = n
        self.count += 1

    def pop(self):
        """Remove and return the top hub ID, or None if empty."""
        if self.is_empty():
            return None
        old = self.top_ptr
        hub_id = old.hub_id
        self.top_ptr = old.next
        self.count -= 1
        return hub_id

    def top(self):
        """Peek at the top hub ID without removing, or None if empty."""
        if self.is_empty():
            return None
        return self.top_ptr.hub_id

    def get_all(self):
        """Walk the chain top → bottom, return a plain list (for display)."""
        result = []
        p = self.top_ptr
        while p is not None:
            result.append(p.hub_id)
            p = p.next
        return result

    def clear(self):
        self.top_ptr = None
        self.count = 0
