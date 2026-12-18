// trees.hpp - TREES
//   Lecture 14: tree terminology (root, parent, child, sibling, leaf, internal node, ancestor, descendant, edge, subtree,
//               depth, height, level), general tree, binary tree, linked (pointer-based) representation
//   Lecture 15: Binary Search Tree (BST property, search, insert, delete leaf / one child / two children, min, max,
//               inorder/preorder/postorder, BinaryNode class, time complexity), decision tree, proper binary tree
//               (external nodes = internal nodes + 1), first-child / next-sibling representation of a general tree
#pragma once
#include <algorithm>
#include <string>
#include "common.hpp"
#include "dynarray.hpp"
#include "stack_queue.hpp"

namespace dsa {

// Binary tree properties (Lecture 14): at most 2^l nodes on level l, at most 2^(h+1)-1 nodes in a tree of height h,
// and a binary tree with n nodes has height at least floor(log2 n).
inline unsigned long long maxNodesAtLevel(unsigned level) { return 1ULL << level; }
inline unsigned long long maxNodesOfHeight(unsigned h) { return (1ULL << (h + 1)) - 1; }
inline int minHeightForNodes(std::size_t n) { int h = -1; while (n) { n >>= 1; ++h; } return h; }

// Finding duplicates with a binary search tree: insert() reports false when the key is already there. O(n log n) on average.

// ====================================== Binary Search Tree ======================================
template <class K, class V, class Comparator = Less<K>>
class BST {
public:
    struct BinaryNode {                                   // linked structure: element + left/right child pointers
        K key; V value; BinaryNode *left = nullptr, *right = nullptr;
        BinaryNode(const K& k, const V& v) : key(k), value(v) {}
    };

    BST() = default;
    BST(const BST&) = delete;
    BST& operator=(const BST&) = delete;
    ~BST() { clear(); }

    bool isEmpty() const { return root_ == nullptr; }
    std::size_t size() const { return count_; }
    void clear() { destroy(root_); root_ = nullptr; count_ = 0; }

    // Insert. Returns true if a new node was created, false if the key already existed (value replaced).
    bool insert(const K& k, const V& v) { bool added = false; root_ = insert(root_, k, v, added); if (added) ++count_; return added; }

    V* find(const K& k) const { BinaryNode* n = find(root_, k); return n ? &n->value : nullptr; }       // recursive search
    bool contains(const K& k) const { return find(root_, k) != nullptr; }

    const K* findMin() const { BinaryNode* n = minNode(root_); return n ? &n->key : nullptr; }           // left-most node
    const K* findMax() const { BinaryNode* n = root_; if (!n) return nullptr; while (n->right) n = n->right; return &n->key; }

    bool remove(const K& k) { bool removed = false; root_ = remove(root_, k, removed); if (removed) --count_; return removed; }

    template <class F> void inorder(F visit) const { inorder(root_, visit); }      // left, node, right  -> SORTED order
    template <class F> void preorder(F visit) const { preorder(root_, visit); }    // node, left, right
    template <class F> void postorder(F visit) const { postorder(root_, visit); }  // left, right, node
    template <class F> void reverseInorder(F visit) const { reverseInorder(root_, visit); }   // largest first

    int height() const { return height(root_); }                                    // empty = -1, single node = 0

    // ---- binary-tree shapes (Lecture 14): each one is a different promise about where the nodes are
    bool isStrictlyBinary() const { return strict(root_); }       // "full"/strict: every node has 0 or 2 children
    bool isBalanced() const { return balanced(root_) != -2; }      // heights of the two subtrees differ by at most 1, everywhere
    bool isComplete() const {                                     // every level full except possibly the last, filled left to right
        if (!root_) return true;
        CircularQueue<BinaryNode*> q(count_ + 2);                 // level-order traversal with a queue; after the first gap there may be no more nodes
        q.enqueue(root_); bool gap = false;
        while (!q.isEmpty()) {
            BinaryNode* n = q.dequeue();
            for (BinaryNode* c : {n->left, n->right}) { if (!c) gap = true; else { if (gap) return false; q.enqueue(c); } }
        }
        return true;
    }
    std::size_t externalNodes() const { return leaves(root_); }
    std::size_t internalNodes() const { return count_ - leaves(root_); }

private:
    BinaryNode* root_ = nullptr;
    std::size_t count_ = 0;
    Comparator less_;

    static void destroy(BinaryNode* n) { if (!n) return; destroy(n->left); destroy(n->right); delete n; }
    static BinaryNode* minNode(BinaryNode* n) { while (n && n->left) n = n->left; return n; }

    BinaryNode* insert(BinaryNode* n, const K& k, const V& v, bool& added) {
        if (!n) { added = true; return new BinaryNode(k, v); }
        if (less_(k, n->key)) n->left = insert(n->left, k, v, added);
        else if (less_(n->key, k)) n->right = insert(n->right, k, v, added);
        else n->value = v;
        return n;
    }
    BinaryNode* find(BinaryNode* n, const K& k) const {
        if (!n) return nullptr;
        if (less_(k, n->key)) return find(n->left, k);
        if (less_(n->key, k)) return find(n->right, k);
        return n;
    }
    BinaryNode* remove(BinaryNode* n, const K& k, bool& removed) {
        if (!n) return nullptr;
        if (less_(k, n->key)) n->left = remove(n->left, k, removed);
        else if (less_(n->key, k)) n->right = remove(n->right, k, removed);
        else {
            removed = true;
            if (!n->left && !n->right) { delete n; return nullptr; }                       // case 1: leaf
            if (!n->left || !n->right) { BinaryNode* c = n->left ? n->left : n->right; delete n; return c; }   // case 2: one child
            BinaryNode* s = minNode(n->right);                                              // case 3: two children ->
            n->key = s->key; n->value = s->value;                                           //   copy the in-order successor up
            bool dummy = false;
            n->right = remove(n->right, s->key, dummy);                                     //   then delete the successor
        }
        return n;
    }
    template <class F> static void inorder(BinaryNode* n, F& f) { if (!n) return; inorder(n->left, f); f(n->key, n->value); inorder(n->right, f); }
    template <class F> static void reverseInorder(BinaryNode* n, F& f) { if (!n) return; reverseInorder(n->right, f); f(n->key, n->value); reverseInorder(n->left, f); }
    template <class F> static void preorder(BinaryNode* n, F& f) { if (!n) return; f(n->key, n->value); preorder(n->left, f); preorder(n->right, f); }
    template <class F> static void postorder(BinaryNode* n, F& f) { if (!n) return; postorder(n->left, f); postorder(n->right, f); f(n->key, n->value); }
    static int height(BinaryNode* n) { return n ? 1 + std::max(height(n->left), height(n->right)) : -1; }
    static bool strict(BinaryNode* n) { if (!n) return true; if (!n->left && !n->right) return true; return n->left && n->right && strict(n->left) && strict(n->right); }
    static int balanced(BinaryNode* n) { if (!n) return -1; int l = balanced(n->left), r = balanced(n->right); if (l == -2 || r == -2 || std::abs(l - r) > 1) return -2; return 1 + std::max(l, r); }
    static std::size_t leaves(BinaryNode* n) { if (!n) return 0; if (!n->left && !n->right) return 1; return leaves(n->left) + leaves(n->right); }
};

template <class T>
DynArray<T> findDuplicates(const DynArray<T>& items) {
    BST<T, int> seen; DynArray<T> dup;
    for (std::size_t i = 0; i < items.size(); ++i) if (!seen.insert(items[i], 1)) { bool listed = false; for (std::size_t j = 0; j < dup.size(); ++j) if (dup[j] == items[i]) listed = true; if (!listed) dup.push_back(items[i]); }
    return dup;
}

// ====================================== Decision Tree ======================================
// A PROPER binary tree (every node has 0 or 2 children): internal nodes ask a yes/no question about the
// situation, external nodes (leaves) are the decision. External nodes = internal nodes + 1.
template <class Ctx, class Action>
class DecisionTree {
public:
    using Test = bool (*)(const Ctx&);
    struct Node {
        const char* label; Test test; Action action; Node *yes = nullptr, *no = nullptr;
        bool isLeaf() const { return test == nullptr; }
    };

    DecisionTree() = default;
    DecisionTree(const DecisionTree&) = delete;
    DecisionTree& operator=(const DecisionTree&) = delete;
    ~DecisionTree() { destroy(root_); }

    Node* question(const char* label, Test t, Node* yes, Node* no) { Node* n = new Node{label, t, Action(), yes, no}; return n; }
    Node* decision(const char* label, Action a) { return new Node{label, nullptr, a, nullptr, nullptr}; }
    void setRoot(Node* r) { root_ = r; }

    // Walk from the root answering questions until a leaf is reached. `trail` records the labels visited.
    Action decide(const Ctx& c, DynArray<const char*>* trail = nullptr) const {
        const Node* n = root_;
        while (!n->isLeaf()) {
            if (trail) trail->push_back(n->label);
            n = n->test(c) ? n->yes : n->no;
        }
        if (trail) trail->push_back(n->label);
        return n->action;
    }
    std::size_t internalNodes() const { return count(root_, false); }
    std::size_t externalNodes() const { return count(root_, true); }
    bool isProper() const { return proper(root_); }
    int height() const { return height(root_); }

private:
    Node* root_ = nullptr;
    static void destroy(Node* n) { if (!n) return; destroy(n->yes); destroy(n->no); delete n; }
    static std::size_t count(const Node* n, bool leaves) { if (!n) return 0; return ((n->isLeaf() == leaves) ? 1 : 0) + count(n->yes, leaves) + count(n->no, leaves); }
    static bool proper(const Node* n) { if (!n) return true; if (n->isLeaf()) return !n->yes && !n->no; return n->yes && n->no && proper(n->yes) && proper(n->no); }
    static int height(const Node* n) { return n ? (n->isLeaf() ? 0 : 1 + std::max(height(n->yes), height(n->no))) : -1; }
};

// ====================================== General Tree ======================================
// First-child / next-sibling representation: each node stores only 3 pointers no matter how many children it has.
class GeneralTree {
public:
    struct Node {
        std::string name; int tag; Node *parent, *firstChild, *nextSibling;
        Node(const std::string& n, int t, Node* p) : name(n), tag(t), parent(p), firstChild(nullptr), nextSibling(nullptr) {}
    };

    GeneralTree() = default;
    GeneralTree(const GeneralTree&) = delete;
    GeneralTree& operator=(const GeneralTree&) = delete;
    ~GeneralTree() { destroy(root_); }

    Node* setRoot(const std::string& name, int tag = -1) { destroy(root_); root_ = new Node(name, tag, nullptr); return root_; }
    Node* root() const { return root_; }
    Node* addChild(Node* parent, const std::string& name, int tag = -1) {
        Node* n = new Node(name, tag, parent);
        if (!parent->firstChild) parent->firstChild = n;
        else { Node* s = parent->firstChild; while (s->nextSibling) s = s->nextSibling; s->nextSibling = n; }
        return n;
    }

    static bool isRoot(const Node* n) { return n->parent == nullptr; }
    static bool isLeaf(const Node* n) { return n->firstChild == nullptr; }            // external node
    static bool isInternal(const Node* n) { return n->firstChild != nullptr; }
    static int depth(const Node* n) { int d = 0; while (n->parent) { n = n->parent; ++d; } return d; }   // = level = number of edges to the root
    static int height(const Node* n) { int h = 0; for (Node* c = n->firstChild; c; c = c->nextSibling) h = std::max(h, 1 + height(c)); return h; }
    static std::size_t subtreeSize(const Node* n) { std::size_t s = 1; for (Node* c = n->firstChild; c; c = c->nextSibling) s += subtreeSize(c); return s; }
    static std::size_t childCount(const Node* n) { std::size_t k = 0; for (Node* c = n->firstChild; c; c = c->nextSibling) ++k; return k; }
    static bool isAncestor(const Node* a, const Node* d) { for (const Node* n = d->parent; n; n = n->parent) if (n == a) return true; return false; }
    static bool isDescendant(const Node* d, const Node* a) { return isAncestor(a, d); }
    static bool areSiblings(const Node* a, const Node* b) { return a != b && a->parent && a->parent == b->parent; }
    static DynArray<const Node*> ancestors(const Node* n) { DynArray<const Node*> out; for (const Node* p = n->parent; p; p = p->parent) out.push_back(p); return out; }

    Node* findByTag(int tag) const { return findTag(root_, tag); }
    Node* findByName(const std::string& name) const { return findName(root_, name); }
    template <class F> void preorder(F visit) const { pre(root_, visit); }
    template <class F> void postorder(F visit) const { post(root_, visit); }

private:
    Node* root_ = nullptr;
    static void destroy(Node* n) { if (!n) return; destroy(n->firstChild); destroy(n->nextSibling); delete n; }
    static Node* findTag(Node* n, int tag) { if (!n) return nullptr; if (n->tag == tag) return n; if (Node* r = findTag(n->firstChild, tag)) return r; return findTag(n->nextSibling, tag); }
    static Node* findName(Node* n, const std::string& s) { if (!n) return nullptr; if (n->name == s) return n; if (Node* r = findName(n->firstChild, s)) return r; return findName(n->nextSibling, s); }
    template <class F> static void pre(Node* n, F& f) { if (!n) return; f(n); for (Node* c = n->firstChild; c; c = c->nextSibling) pre(c, f); }
    template <class F> static void post(Node* n, F& f) { if (!n) return; for (Node* c = n->firstChild; c; c = c->nextSibling) post(c, f); f(n); }
};

}  // namespace dsa
