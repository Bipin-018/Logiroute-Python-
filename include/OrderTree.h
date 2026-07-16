#ifndef ORDERTREE_H
#define ORDERTREE_H

#include "Order.h"

// TREE UNIT — Order history, keyed on orderId.
//
// Stage 8 builds this as a plain Binary Search Tree.
// Stage 9 adds AVL balancing to the SAME class.
//
// Why this exists: orders vanish from the queue once dispatched, but a dispatcher
// still needs to answer "where is order 1003?". History grows all day, so O(log n)
// lookup is a real gain here — unlike the MinHeap, this one is genuinely faster at
// realistic sizes.
//
// Why AVL: order IDs are sequential (1001, 1002, 1003...). Inserting sorted keys into
// a plain BST sends every node right — the tree degenerates into a linked list of
// height n, and lookup decays to O(n). The BST becomes the very thing it replaced.
// Rotations fix it. Compare height() before and after: 15 vs 4 on 15 orders.

struct TreeNode {
    Order     data;
    int       height;    // leaf = 1. Unused until Stage 9; set it anyway in Stage 8.
    TreeNode* left;
    TreeNode* right;

    TreeNode(const Order& o)
        : data(o), height(1), left(nullptr), right(nullptr) {}
};

class OrderTree {
private:
    TreeNode* root;
    int       count;

    // --- recursive helpers (Stage 8) ---
    TreeNode* insertNode(TreeNode* node, const Order& o);
    TreeNode* findNode(TreeNode* node, int orderId) const;
    void      inorder(TreeNode* node) const;
    void      destroy(TreeNode* node);          // post-order: children before parent
    int       subtreeHeight(TreeNode* node) const;

    // --- AVL (Stage 9) ---
    int       nodeHeight(TreeNode* node) const; // null-safe: returns 0 for nullptr
    void      updateHeight(TreeNode* node);
    int       balanceFactor(TreeNode* node) const;  // height(left) - height(right)
    TreeNode* rotateRight(TreeNode* y);
    TreeNode* rotateLeft(TreeNode* x);
    TreeNode* rebalance(TreeNode* node);        // the 4 cases: LL, LR, RR, RL

public:
    OrderTree();
    ~OrderTree();

    void insert(const Order& o);                  // O(log n) once balanced
    bool find(int orderId, Order& out) const;     // false if no such order
    bool updateStatus(int orderId, int newStatus);
    void displayInorder() const;                  // sorted by orderId
    void displayStats() const;                    // count + height  <- the AVL demo

    int  size()   const;
    int  height() const;   // 0 for empty. THE number that proves AVL works.
};

#endif
