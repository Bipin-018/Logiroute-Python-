# order_tree.py — Port of OrderTree.h / OrderTree.cpp
# Order history, keyed on orderId.
#
# Two modes controlled by avl_enabled:
#   False → plain BST (sequential inserts degenerate to height n)
#   True  → AVL rotations keep height O(log n)
#
# The GUI demos both to show height 15 vs 4 on 15 sequential orders.

from order import Order, status_name


class TreeNode:
    """BST / AVL node — same fields as the C++ struct."""

    def __init__(self, order):
        self.data = order
        self.height = 1       # leaf = 1
        self.left = None
        self.right = None


class OrderTree:
    """BST with optional AVL balancing — same rotation logic as C++."""

    def __init__(self, avl_enabled=True):
        self.root = None
        self.count = 0
        self.avl_enabled = avl_enabled

    def size(self):
        return self.count

    # ---- public API (mirrors C++) ------------------------------------

    def insert(self, order):
        self.root = self._insert_node(self.root, order)
        self.count += 1

    def find(self, order_id):
        """Return the Order if found, else None."""
        node = self._find_node(self.root, order_id)
        if node is None:
            return None
        return node.data

    def update_status(self, order_id, new_status):
        node = self._find_node(self.root, order_id)
        if node is None:
            return False
        node.data.status = new_status
        return True

    def inorder_list(self):
        """Return a list of Orders in sorted order (for display)."""
        result = []
        self._inorder(self.root, result)
        return result

    def height(self):
        """0 for empty.  THE number that proves AVL works."""
        return self._subtree_height(self.root)

    # ---- Stage 8 — BST recursive helpers -----------------------------

    def _insert_node(self, node, order):
        if node is None:
            return TreeNode(order)
        if order.order_id < node.data.order_id:
            node.left = self._insert_node(node.left, order)
        elif order.order_id > node.data.order_id:
            node.right = self._insert_node(node.right, order)
        else:
            return node        # duplicate id — ignore

        self._update_height(node)
        if self.avl_enabled:
            return self._rebalance(node)
        return node

    def _find_node(self, node, order_id):
        if node is None or node.data.order_id == order_id:
            return node
        if order_id < node.data.order_id:
            return self._find_node(node.left, order_id)
        return self._find_node(node.right, order_id)

    def _inorder(self, node, result):
        if node is None:
            return
        self._inorder(node.left, result)
        result.append(node.data)
        self._inorder(node.right, result)

    def _subtree_height(self, node):
        if node is None:
            return 0
        l = self._subtree_height(node.left)
        r = self._subtree_height(node.right)
        return 1 + max(l, r)

    # ---- Stage 9 — AVL balancing (same 4-case logic as C++) ----------

    def _node_height(self, node):
        """Null-safe: returns 0 for None."""
        return node.height if node else 0

    def _update_height(self, node):
        node.height = 1 + max(self._node_height(node.left),
                              self._node_height(node.right))

    def _balance_factor(self, node):
        if node is None:
            return 0
        return self._node_height(node.left) - self._node_height(node.right)

    def _rotate_right(self, y):
        #       y                 x
        #      / \               / \
        #     x   C     =>      A   y
        #    / \                   / \
        #   A   B                 B   C
        x = y.left
        b = x.right
        x.right = y
        y.left = b
        self._update_height(y)    # y first — it's now the CHILD
        self._update_height(x)
        return x

    def _rotate_left(self, x):
        y = x.right
        b = y.left
        y.left = x
        x.right = b
        self._update_height(x)    # x first — it's now the CHILD
        self._update_height(y)
        return y

    def _rebalance(self, node):
        bf = self._balance_factor(node)

        if bf > 1 and self._balance_factor(node.left) >= 0:       # LL
            return self._rotate_right(node)
        if bf > 1 and self._balance_factor(node.left) < 0:        # LR
            node.left = self._rotate_left(node.left)
            return self._rotate_right(node)
        if bf < -1 and self._balance_factor(node.right) <= 0:     # RR
            return self._rotate_left(node)
        if bf < -1 and self._balance_factor(node.right) > 0:      # RL
            node.right = self._rotate_right(node.right)
            return self._rotate_left(node)

        return node   # already balanced
