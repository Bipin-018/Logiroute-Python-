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
    // TODO: root = insertNode(root, o); ++count;
    (void)o;
}

TreeNode* OrderTree::insertNode(TreeNode* node, const Order& o) {
    // TODO (recursive — this is the Stack-and-Recursion unit too):
    //   if (node == nullptr) return new TreeNode(o);
    //   if (o.orderId < node->data.orderId)
    //       node->left  = insertNode(node->left, o);
    //   else if (o.orderId > node->data.orderId)
    //       node->right = insertNode(node->right, o);
    //   else return node;                       // duplicate id — ignore
    //   return node;
    //
    // STAGE 9 adds two lines before the return:
    //   updateHeight(node);
    //   return rebalance(node);
    (void)node; (void)o;
    return nullptr;
}

bool OrderTree::find(int orderId, Order& out) const {
    // TODO: TreeNode* n = findNode(root, orderId);
    //       if (!n) return false;
    //       out = n->data;  return true;
    (void)orderId; (void)out;
    return false;
}

TreeNode* OrderTree::findNode(TreeNode* node, int orderId) const {
    // TODO (recursive):
    //   if (!node || node->data.orderId == orderId) return node;
    //   return orderId < node->data.orderId ? findNode(node->left,  orderId)
    //                                       : findNode(node->right, orderId);
    (void)node; (void)orderId;
    return nullptr;
}

bool OrderTree::updateStatus(int orderId, int newStatus) {
    // TODO: findNode(root, orderId); if found, set n->data.status = newStatus.
    //       Note: must NOT be const — you're modifying the node in place.
    (void)orderId; (void)newStatus;
    return false;
}

void OrderTree::displayInorder() const {
    // TODO: header row, then inorder(root). Inorder on a BST emits keys in
    //       ascending order — so this prints the full history sorted by orderId
    //       for free, with no sorting step.
}

void OrderTree::inorder(TreeNode* node) const {
    // TODO (recursive): left subtree, then this node, then right subtree.
    //   if (!node) return;
    //   inorder(node->left);
    //   print node->data (id, customer, statusName(status));
    //   inorder(node->right);
    (void)node;
}

void OrderTree::destroy(TreeNode* node) {
    // TODO (recursive, POST-order — children before parent):
    //   if (!node) return;
    //   destroy(node->left);
    //   destroy(node->right);
    //   delete node;
    //
    // Order matters. Delete the parent first and you've lost the pointers to
    // its children — instant leak.
    (void)node;
}

int OrderTree::subtreeHeight(TreeNode* node) const {
    // TODO (recursive, used by height() and for the Stage 8 demo):
    //   if (!node) return 0;
    //   int l = subtreeHeight(node->left), r = subtreeHeight(node->right);
    //   return 1 + (l > r ? l : r);
    (void)node;
    return 0;
}

int OrderTree::height() const {
    // TODO: return subtreeHeight(root);
    return 0;
}

void OrderTree::displayStats() const {
    // TODO: print count, height(), and the ideal height for this count
    //       (ceil(log2(n+1))). The gap between actual and ideal IS the demo.
    //
    //   Stage 8, 15 sequential orders:  height 15  (degenerate — a linked list)
    //   Stage 9, same 15 orders:        height 4   (balanced)
    //
    // Screenshot both. That contrast is the balanced-binary-tree unit.
}

// ============================================================================
//  STAGE 9 — AVL balancing
//  Do NOT write these until Stage 8's BST is working and you have SEEN the
//  degenerate height. The broken version is the reason for the fixed one.
// ============================================================================

int OrderTree::nodeHeight(TreeNode* node) const {
    // TODO: null-safe accessor. return node ? node->height : 0;
    //       Every AVL routine below leans on this. Do not read node->height directly.
    (void)node;
    return 0;
}

void OrderTree::updateHeight(TreeNode* node) {
    // TODO: int l = nodeHeight(node->left), r = nodeHeight(node->right);
    //       node->height = 1 + (l > r ? l : r);
    (void)node;
}

int OrderTree::balanceFactor(TreeNode* node) const {
    // TODO: if (!node) return 0;
    //       return nodeHeight(node->left) - nodeHeight(node->right);
    //
    //  > +1  => left-heavy
    //  < -1  => right-heavy
    //  AVL invariant: every node's factor is -1, 0, or +1.
    (void)node;
    return 0;
}

TreeNode* OrderTree::rotateRight(TreeNode* y) {
    // TODO:
    //       y                 x
    //      / .               / .
    //     x   C     =>      A   y
    //    / .                   / .
    //   A   B                 B   C
    //   (dots are backslashes - a trailing backslash would continue the comment)
    //
    //   TreeNode* x = y->left;
    //   TreeNode* B = x->right;
    //   x->right = y;
    //   y->left  = B;
    //   updateHeight(y);     // y first — it's now the CHILD
    //   updateHeight(x);
    //   return x;            // x is the new subtree root
    //
    // Update y before x. x's height depends on y's.
    (void)y;
    return nullptr;
}

TreeNode* OrderTree::rotateLeft(TreeNode* x) {
    // TODO: exact mirror of rotateRight. Swap every left/right.
    //   TreeNode* y = x->right;
    //   TreeNode* B = y->left;
    //   y->left  = x;
    //   x->right = B;
    //   updateHeight(x);
    //   updateHeight(y);
    //   return y;
    (void)x;
    return nullptr;
}

TreeNode* OrderTree::rebalance(TreeNode* node) {
    // TODO: the four cases. bf = balanceFactor(node);
    //
    //   LL  bf > 1  && balanceFactor(node->left)  >= 0
    //         -> return rotateRight(node);
    //
    //   LR  bf > 1  && balanceFactor(node->left)  <  0
    //         -> node->left = rotateLeft(node->left);
    //            return rotateRight(node);
    //
    //   RR  bf < -1 && balanceFactor(node->right) <= 0
    //         -> return rotateLeft(node);
    //
    //   RL  bf < -1 && balanceFactor(node->right) >  0
    //         -> node->right = rotateRight(node->right);
    //            return rotateLeft(node);
    //
    //   otherwise: return node;   // already balanced
    //
    // Sequential order IDs hit the RR case every time — each insert goes right,
    // the tree leans right, and a left rotation pulls it back. That single case
    // is what stops your history degenerating into a linked list.
    (void)node;
    return nullptr;
}
