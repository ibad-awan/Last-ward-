// lists.hpp - LINKED LISTS
//   Lecture 7/8 : singly linked list (head, next, size, cur/prev/newPtr/temp, insert front/middle/end,
//                 insert into a SORTED list, delete beginning/end/position/by key, retrieve, getLength, isEmpty, destructor)
//   Lecture 11  : doubly linked list (prev/data/next, head+tail, add_front/add_before/add_after/add_end,
//                 delete first/inner/last, forward + backward traversal)
#pragma once
#include "common.hpp"

namespace dsa {

// =============================== singly linked list ===============================
template <class T>
class LinkedList {
public:
    struct Node { T data; Node* next; Node(const T& d, Node* n = nullptr) : data(d), next(n) {} };

    LinkedList() = default;
    LinkedList(const LinkedList& o) { for (Node* c = o.head_; c; c = c->next) insertEnd(c->data); }
    LinkedList(LinkedList&& o) noexcept : head_(o.head_), size_(o.size_) { o.head_ = nullptr; o.size_ = 0; }
    LinkedList& operator=(const LinkedList& o) { if (this != &o) { clear(); for (Node* c = o.head_; c; c = c->next) insertEnd(c->data); } return *this; }
    LinkedList& operator=(LinkedList&& o) noexcept { if (this != &o) { clear(); head_ = o.head_; size_ = o.size_; o.head_ = nullptr; o.size_ = 0; } return *this; }
    ~LinkedList() { clear(); }                                   // memory cleanup (delete / free / destructor)

    bool isEmpty() const { return head_ == nullptr; }
    std::size_t getLength() const { return size_; }
    Node* headNode() const { return head_; }

    void insertFront(const T& v) { head_ = new Node(v, head_); ++size_; }

    void insertEnd(const T& v) {
        Node* newPtr = new Node(v);
        if (!head_) head_ = newPtr;
        else { Node* cur = head_; while (cur->next) cur = cur->next; cur->next = newPtr; }
        ++size_;
    }

    // insert at position (0 = front). Between two nodes: prev -> newPtr -> cur
    bool insertAt(std::size_t pos, const T& v) {
        if (pos > size_) return false;
        if (pos == 0) { insertFront(v); return true; }
        Node* prev = head_;
        for (std::size_t i = 1; i < pos; ++i) prev = prev->next;
        prev->next = new Node(v, prev->next);
        ++size_;
        return true;
    }

    // Insert into a list that is kept SORTED: walk with cur/prev until the insertion point is found.
    template <class Cmp>
    void insertSorted(const T& v, Cmp before) {                  // before(a,b) == true  -> a belongs ahead of b
        Node *cur = head_, *prev = nullptr;
        while (cur && before(cur->data, v)) { prev = cur; cur = cur->next; }
        Node* newPtr = new Node(v, cur);
        if (prev) prev->next = newPtr; else head_ = newPtr;
        ++size_;
    }

    bool removeFront() {
        if (!head_) return false;
        Node* temp = head_; head_ = head_->next; delete temp; --size_; return true;
    }
    bool removeEnd() {
        if (!head_) return false;
        if (!head_->next) return removeFront();
        Node* prev = head_;
        while (prev->next->next) prev = prev->next;
        delete prev->next; prev->next = nullptr; --size_; return true;
    }
    bool removeAt(std::size_t pos) {
        if (pos >= size_) return false;
        if (pos == 0) return removeFront();
        Node* prev = head_;
        for (std::size_t i = 1; i < pos; ++i) prev = prev->next;
        Node* temp = prev->next; prev->next = temp->next; delete temp; --size_; return true;
    }
    bool removeByKey(const T& key) {                              // delete by key (first match)
        Node *cur = head_, *prev = nullptr;
        while (cur && !(cur->data == key)) { prev = cur; cur = cur->next; }
        if (!cur) return false;
        if (prev) prev->next = cur->next; else head_ = cur->next;
        delete cur; --size_; return true;
    }
    T& retrieve(std::size_t pos) {
        if (pos >= size_) throw std::out_of_range("LinkedList::retrieve");
        Node* cur = head_; for (std::size_t i = 0; i < pos; ++i) cur = cur->next; return cur->data;
    }
    bool contains(const T& key) const { for (Node* c = head_; c; c = c->next) if (c->data == key) return true; return false; }
    template <class F> void traverse(F visit) const { for (Node* c = head_; c; c = c->next) visit(c->data); }
    void clear() { while (head_) removeFront(); }

    // minimal forward iterator so range-for works
    struct Iter { Node* n; T& operator*() const { return n->data; } Iter& operator++() { n = n->next; return *this; } bool operator!=(const Iter& o) const { return n != o.n; } };
    Iter begin() const { return Iter{head_}; }
    Iter end() const { return Iter{nullptr}; }

private:
    Node* head_ = nullptr;
    std::size_t size_ = 0;
};

// =============================== doubly linked list ===============================
template <class T>
class DoublyLinkedList {
public:
    struct Node { T data; Node* prev; Node* next; Node(const T& d) : data(d), prev(nullptr), next(nullptr) {} };

    DoublyLinkedList() = default;
    DoublyLinkedList(const DoublyLinkedList& o) { for (Node* c = o.head_; c; c = c->next) addEnd(c->data); }
    DoublyLinkedList& operator=(const DoublyLinkedList& o) { if (this != &o) { clear(); for (Node* c = o.head_; c; c = c->next) addEnd(c->data); } return *this; }
    ~DoublyLinkedList() { clear(); }

    bool isEmpty() const { return !head_; }
    std::size_t length() const { return size_; }
    Node* front() const { return head_; }
    Node* back() const { return tail_; }

    Node* addFront(const T& v) {
        Node* n = new Node(v); n->next = head_;
        if (head_) head_->prev = n; else tail_ = n;
        head_ = n; ++size_; return n;
    }
    Node* addEnd(const T& v) {
        Node* n = new Node(v); n->prev = tail_;
        if (tail_) tail_->next = n; else head_ = n;
        tail_ = n; ++size_; return n;
    }
    Node* addAfter(Node* at, const T& v) {                        // at -> new -> at->next
        if (!at || at == tail_) return addEnd(v);
        Node* n = new Node(v); n->prev = at; n->next = at->next;
        at->next->prev = n; at->next = n; ++size_; return n;
    }
    Node* addBefore(Node* at, const T& v) {
        if (!at || at == head_) return addFront(v);
        return addAfter(at->prev, v);
    }
    void deleteNode(Node* n) {                                    // first node, inner node or last node
        if (!n) return;
        if (n->prev) n->prev->next = n->next; else head_ = n->next;
        if (n->next) n->next->prev = n->prev; else tail_ = n->prev;
        delete n; --size_;
    }
    void deleteFirst() { deleteNode(head_); }
    void deleteLast() { deleteNode(tail_); }
    template <class F> void forward(F visit) const { for (Node* c = head_; c; c = c->next) visit(c->data); }
    template <class F> void backward(F visit) const { for (Node* c = tail_; c; c = c->prev) visit(c->data); }
    void clear() { while (head_) deleteNode(head_); }

private:
    Node *head_ = nullptr, *tail_ = nullptr;
    std::size_t size_ = 0;
};

}  // namespace dsa
