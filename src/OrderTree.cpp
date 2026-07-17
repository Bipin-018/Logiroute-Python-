#include "../include/OrderTree.h"
#include <iostream>
using namespace std;

OrderTree::OrderTree() : root(nullptr), count(0) {}

OrderTree::~OrderTree() { destroy(root); }

int OrderTree::size() const { return count; }

// ============================================================================
//  STAGE 8 — Binary Search Tree
// ============================================================================

void OrderTree::insert(const Order& o) {
    root = insertNode(root, o);
    ++count;
}

TreeNode* OrderTree::insertNode(TreeNode* node, const Order& o) {
    if (node == nullptr) return new TreeNode(o);
    if (o.orderId < node->data.orderId)
        node->left  = insertNode(node->left, o);
    else if (o.orderId > node->data.orderId)
        node->right = insertNode(node->right, o);
    else
        return node;                       // duplicate id — ignore

    updateHeight(node);
    return rebalance(node);
}

bool OrderTree::find(int orderId, Order& out) const {
    TreeNode* n = findNode(root, orderId);
    if (!n) return false;
    out = n->data;
    return true;
}

TreeNode* OrderTree::findNode(TreeNode* node, int orderId) const {
    if (!node || node->data.orderId == orderId) return node;
    return orderId < node->data.orderId ? findNode(node->left,  orderId)
                                         : findNode(node->right, orderId);
}

bool OrderTree::updateStatus(int orderId, int newStatus) {
    TreeNode* n = findNode(root, orderId);
    if (!n) return false;
    n->data.status = newStatus;
    return true;
}

void OrderTree::displayInorder() const {
    if (count == 0) {
        cout << "(no orders yet)\n";
        return;
    }
    cout.setf(ios::left);
    cout.width(7);  cout << "ID";
    cout.width(20); cout << "Customer";
    cout << "Status\n";
    inorder(root);
}

void OrderTree::inorder(TreeNode* node) const {
    if (!node) return;
    inorder(node->left);
    cout.setf(ios::left);
    cout.width(7);  cout << node->data.orderId;
    cout.width(20); cout << node->data.customer;
    cout << statusName(node->data.status) << "\n";
    inorder(node->right);
}

void OrderTree::destroy(TreeNode* node) {
    if (!node) return;
    destroy(node->left);
    destroy(node->right);
    delete node;
}

int OrderTree::subtreeHeight(TreeNode* node) const {
    if (!node) return 0;
    int l = subtreeHeight(node->left);
    int r = subtreeHeight(node->right);
    return 1 + (l > r ? l : r);
}

int OrderTree::height() const {
    return subtreeHeight(root);
}

void OrderTree::displayStats() const {
    cout << "Total orders: " << count << "\n";
    cout << "Tree height:  " << height() << "\n";

    // Ideal height for n nodes is ceil(log2(n+1)); the gap between this and
    // the actual height above IS the demo (degenerate BST vs balanced AVL).
    int idealHeight = 0;
    int cap = 1;
    while (cap < count + 1) { cap *= 2; ++idealHeight; }
    cout << "Ideal height: " << idealHeight << "\n";
}

// ============================================================================
//  STAGE 9 — AVL balancing
//  Do NOT write these until Stage 8's BST is working and you have SEEN the
//  degenerate height. The broken version is the reason for the fixed one.
// ============================================================================

int OrderTree::nodeHeight(TreeNode* node) const {
    return node ? node->height : 0;
}

void OrderTree::updateHeight(TreeNode* node) {
    int l = nodeHeight(node->left);
    int r = nodeHeight(node->right);
    node->height = 1 + (l > r ? l : r);
}

int OrderTree::balanceFactor(TreeNode* node) const {
    if (!node) return 0;
    return nodeHeight(node->left) - nodeHeight(node->right);
}

TreeNode* OrderTree::rotateRight(TreeNode* y) {
    //       y                 x
    //      /  .               /  .
    //     x    C     =>      A    y
    //    /  .                    /  .
    //   A    B                  B    C
    //   (dots stand in for the right-leaning slash of the diagram)
    TreeNode* x = y->left;
    TreeNode* B = x->right;
    x->right = y;
    y->left  = B;
    updateHeight(y);     // y first — it's now the CHILD
    updateHeight(x);
    return x;             // x is the new subtree root
}

TreeNode* OrderTree::rotateLeft(TreeNode* x) {
    TreeNode* y = x->right;
    TreeNode* B = y->left;
    y->left  = x;
    x->right = B;
    updateHeight(x);      // x first — it's now the CHILD
    updateHeight(y);
    return y;              // y is the new subtree root
}

TreeNode* OrderTree::rebalance(TreeNode* node) {
    int bf = balanceFactor(node);

    if (bf > 1 && balanceFactor(node->left) >= 0) {          // LL
        return rotateRight(node);
    }
    if (bf > 1 && balanceFactor(node->left) < 0) {            // LR
        node->left = rotateLeft(node->left);
        return rotateRight(node);
    }
    if (bf < -1 && balanceFactor(node->right) <= 0) {         // RR
        return rotateLeft(node);
    }
    if (bf < -1 && balanceFactor(node->right) > 0) {          // RL
        node->right = rotateRight(node->right);
        return rotateLeft(node);
    }

    return node;   // already balanced
}
