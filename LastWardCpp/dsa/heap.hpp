// heap.hpp - BINARY HEAP + PRIORITY QUEUE
//   Lecture 10: priority queue ADT, (key,value) entries, FCFS tie-breaking for equal priorities, total order
//   Lecture 16: comparator classes (function objects, operator()), min/max heap, complete binary tree stored in an array,
//               heap property, insertion with BUBBLE UP, deleteMin with BUBBLE DOWN, height O(log N), heap sort
//   Lecture 17: class template, constructors (default + initial items), dynamic array (our DynArray), currentSize,
//               isEmpty/findMin/insert(lvalue)/insert(rvalue)/deleteMin/makeEmpty/buildHeap/percolateDown,
//               std::move / swap, underflow exception
#pragma once
#include "common.hpp"
#include "dynarray.hpp"
#include "lists.hpp"

namespace dsa {

template <class T, class Comparator = Less<T>>
class BinaryHeap {
public:
    explicit BinaryHeap(Comparator cmp = Comparator()) : cmp_(cmp) { array_.push_back(T()); }   // slot 0 is unused (1-based indexing)

    // constructor with initial items: copy them in, then buildHeap() in O(N)
    explicit BinaryHeap(const DynArray<T>& items, Comparator cmp = Comparator()) : cmp_(cmp) {
        array_.push_back(T());
        for (std::size_t i = 0; i < items.size(); ++i) array_.push_back(items[i]);
        currentSize_ = items.size();
        buildHeap();
    }

    bool isEmpty() const { return currentSize_ == 0; }
    std::size_t size() const { return currentSize_; }

    const T& findMin() const { if (isEmpty()) throw UnderflowException("heap underflow"); return array_[1]; }

    // insert(const T&) : lvalue reference  -> copies x
    void insert(const T& x) { T copy = x; insert(std::move(copy)); }

    // insert(T&&) : rvalue reference -> moves x, then BUBBLES UP (percolate up) the hole
    void insert(T&& x) {
        array_.push_back(T());
        std::size_t hole = ++currentSize_;
        for (; hole > 1 && cmp_(x, array_[hole / 2]); hole /= 2) array_[hole] = std::move(array_[hole / 2]);
        array_[hole] = std::move(x);
    }

    void deleteMin() {
        if (isEmpty()) throw UnderflowException("heap underflow");
        array_[1] = std::move(array_[currentSize_]);
        array_.pop_back();
        --currentSize_;
        if (currentSize_ > 0) percolateDown(1);
    }
    void deleteMin(T& minItem) { minItem = findMin(); deleteMin(); }

    void makeEmpty() { array_.clear(); array_.push_back(T()); currentSize_ = 0; }

    // height of the underlying complete binary tree: floor(log2 N)  -> every operation is O(log N)
    int height() const { int h = 0; for (std::size_t n = currentSize_; n > 1; n /= 2) ++h; return h; }

    // heap-order check (used by the unit tests): every child must not come before its parent
    bool isHeap() const {
        for (std::size_t i = 2; i <= currentSize_; ++i) if (cmp_(array_[i], array_[i / 2])) return false;
        return true;
    }

private:
    std::size_t currentSize_ = 0;
    DynArray<T> array_;
    Comparator cmp_;

    void buildHeap() { for (std::size_t i = currentSize_ / 2; i > 0; --i) percolateDown(i); }

    // BUBBLE DOWN: sink the item at `hole` until neither child is better than it
    void percolateDown(std::size_t hole) {
        T tmp = std::move(array_[hole]);
        for (;;) {
            std::size_t child = hole * 2;
            if (child > currentSize_) break;
            if (child != currentSize_ && cmp_(array_[child + 1], array_[child])) ++child;
            if (cmp_(array_[child], tmp)) array_[hole] = std::move(array_[child]); else break;
            hole = child;
        }
        array_[hole] = std::move(tmp);
    }
};

// ---------------------------------------------------------------------------------------------
// Priority Queue ADT on top of the heap: ties are broken first-come-first-served (Lecture 10).
// ---------------------------------------------------------------------------------------------
template <class T, class Comparator = Less<T>>
class PriorityQueue {
    struct Entry { T value; unsigned long seq; };
    struct EntryCmp {
        Comparator c;
        bool operator()(const Entry& a, const Entry& b) const {
            if (c(a.value, b.value)) return true;
            if (c(b.value, a.value)) return false;
            return a.seq < b.seq;                            // equal priority -> earlier arrival first
        }
    };
public:
    void insert(const T& v) { heap_.insert(Entry{v, counter_++}); }
    const T& min() const { return heap_.findMin().value; }   // the "best" entry according to the comparator
    T removeMin() { Entry e; heap_.deleteMin(e); return e.value; }
    bool empty() const { return heap_.isEmpty(); }
    std::size_t size() const { return heap_.size(); }
private:
    BinaryHeap<Entry, EntryCmp> heap_;
    unsigned long counter_ = 0;
};

// ---------------------------------------------------------------------------------------------
// The same ADT on an ordered linked list (Lecture 10): insert walks to the right place O(n), removeMin is O(1).
// An UNSORTED list would be the reverse (insert O(1), removeMin O(n)); the heap gives O(log n) for both.
// ---------------------------------------------------------------------------------------------
template <class T, class Comparator = Less<T>>
class SortedListPriorityQueue {
public:
    void insert(const T& v) {                               // goes AFTER equal entries -> first come, first served
        Comparator c; list_.insertSorted(v, [&](const T& a, const T& b) { return !c(b, a); });
    }
    const T& min() const { if (list_.isEmpty()) throw UnderflowException("priority queue underflow"); return list_.headNode()->data; }
    T removeMin() { T v = min(); list_.removeFront(); return v; }
    bool empty() const { return list_.isEmpty(); }
    std::size_t size() const { return list_.getLength(); }
private:
    LinkedList<T> list_;
};

}  // namespace dsa
