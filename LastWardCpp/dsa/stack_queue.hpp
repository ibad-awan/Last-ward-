// stack_queue.hpp - STACK, QUEUE and DEQUE as Abstract Data Types with TWO implementations each.
//   Lecture 3 : ADT = interface ("what") separated from implementation ("how"); encapsulation
//   Lecture 4/5: Stack ADT - LIFO, push/pop/peek/isEmpty/isFull, overflow + underflow, array & linked implementations
//   Lecture 8/9: Queue ADT - FIFO, front/rear, enqueue/dequeue, linear vs CIRCULAR queue (modulo wrap-around),
//                linked (dynamic) queue, double-ended queue (deque)
#pragma once
#include "common.hpp"
#include "lists.hpp"

namespace dsa {

// ---------------------------------- Stack ADT ----------------------------------
template <class T>
class StackADT {                                   // the abstract data type: only WHAT a stack can do
public:
    virtual ~StackADT() = default;
    virtual void push(const T& v) = 0;
    virtual T pop() = 0;
    virtual const T& peek() const = 0;
    virtual bool isEmpty() const = 0;
    virtual bool isFull() const = 0;
    virtual std::size_t size() const = 0;
};

template <class T>
class ArrayStack : public StackADT<T> {            // implementation 1: array + top index
public:
    explicit ArrayStack(std::size_t maxStack = 64) : maxStack_(maxStack), items_(new T[maxStack]) {}
    ArrayStack(const ArrayStack&) = delete;
    ArrayStack& operator=(const ArrayStack&) = delete;
    ~ArrayStack() override { delete[] items_; }
    void push(const T& v) override { if (isFull()) throw OverflowException("stack overflow"); items_[top_++] = v; }
    T pop() override { if (isEmpty()) throw UnderflowException("stack underflow"); return items_[--top_]; }
    const T& peek() const override { if (isEmpty()) throw UnderflowException("stack underflow"); return items_[top_ - 1]; }
    bool isEmpty() const override { return top_ == 0; }
    bool isFull() const override { return top_ == maxStack_; }
    std::size_t size() const override { return top_; }
private:
    std::size_t maxStack_, top_ = 0;
    T* items_;
};

template <class T>
class LinkedStack : public StackADT<T> {           // implementation 2: the top is the head of a linked list
public:
    void push(const T& v) override { list_.insertFront(v); }
    T pop() override { if (list_.isEmpty()) throw UnderflowException("stack underflow"); T v = list_.headNode()->data; list_.removeFront(); return v; }
    const T& peek() const override { if (list_.isEmpty()) throw UnderflowException("stack underflow"); return list_.headNode()->data; }
    bool isEmpty() const override { return list_.isEmpty(); }
    bool isFull() const override { return false; }
    std::size_t size() const override { return list_.getLength(); }
private:
    LinkedList<T> list_;
};

// ---------------------------------- Queue ADT ----------------------------------
template <class T>
class QueueADT {
public:
    virtual ~QueueADT() = default;
    virtual void enqueue(const T& v) = 0;
    virtual T dequeue() = 0;
    virtual const T& peek() const = 0;
    virtual bool isEmpty() const = 0;
    virtual bool isFull() const = 0;
    virtual std::size_t size() const = 0;
};

// Circular queue: front/rear wrap around with the modulo operator, so no element shifting is needed.
template <class T>
class CircularQueue : public QueueADT<T> {
public:
    explicit CircularQueue(std::size_t capacity = 64) : cap_(capacity), items_(new T[capacity]) {}
    CircularQueue(const CircularQueue&) = delete;
    CircularQueue& operator=(const CircularQueue&) = delete;
    ~CircularQueue() override { delete[] items_; }
    void enqueue(const T& v) override { if (isFull()) throw OverflowException("queue overflow"); items_[(front_ + count_) % cap_] = v; ++count_; }
    T dequeue() override { if (isEmpty()) throw UnderflowException("queue underflow"); T v = items_[front_]; front_ = (front_ + 1) % cap_; --count_; return v; }
    const T& peek() const override { if (isEmpty()) throw UnderflowException("queue underflow"); return items_[front_]; }
    bool isEmpty() const override { return count_ == 0; }
    bool isFull() const override { return count_ == cap_; }
    std::size_t size() const override { return count_; }
    void clear() { front_ = count_ = 0; }
private:
    std::size_t cap_, front_ = 0, count_ = 0;
    T* items_;
};

// Dynamic queue: front and rear pointers into a linked list.
template <class T>
class LinkedQueue : public QueueADT<T> {
    struct Node { T data; Node* next; };
public:
    LinkedQueue() = default;
    LinkedQueue(const LinkedQueue&) = delete;
    LinkedQueue& operator=(const LinkedQueue&) = delete;
    ~LinkedQueue() override { clear(); }
    void enqueue(const T& v) override { Node* n = new Node{v, nullptr}; if (rear_) rear_->next = n; else front_ = n; rear_ = n; ++count_; }
    T dequeue() override {
        if (isEmpty()) throw UnderflowException("queue underflow");
        Node* temp = front_; T v = temp->data; front_ = front_->next; if (!front_) rear_ = nullptr; delete temp; --count_; return v;
    }
    const T& peek() const override { if (isEmpty()) throw UnderflowException("queue underflow"); return front_->data; }
    bool isEmpty() const override { return front_ == nullptr; }
    bool isFull() const override { return false; }
    std::size_t size() const override { return count_; }
    void clear() { while (front_) dequeue(); }
private:
    Node *front_ = nullptr, *rear_ = nullptr;
    std::size_t count_ = 0;
};

// Double-ended queue on a circular array: insert/delete at BOTH ends (does not follow strict FIFO).
template <class T>
class Deque {
public:
    explicit Deque(std::size_t capacity = 16) : cap_(capacity), items_(new T[capacity]) {}
    Deque(const Deque& o) : cap_(o.cap_), front_(o.front_), count_(o.count_), items_(new T[o.cap_]) { for (std::size_t i = 0; i < cap_; ++i) items_[i] = o.items_[i]; }
    Deque& operator=(const Deque& o) {
        if (this != &o) { delete[] items_; cap_ = o.cap_; front_ = o.front_; count_ = o.count_; items_ = new T[cap_]; for (std::size_t i = 0; i < cap_; ++i) items_[i] = o.items_[i]; }
        return *this;
    }
    ~Deque() { delete[] items_; }
    bool isEmpty() const { return count_ == 0; }
    bool isFull() const { return count_ == cap_; }
    std::size_t size() const { return count_; }
    void insertFront(const T& v) { if (isFull()) throw OverflowException("deque overflow"); front_ = (front_ + cap_ - 1) % cap_; items_[front_] = v; ++count_; }
    void insertRear(const T& v)  { if (isFull()) throw OverflowException("deque overflow"); items_[(front_ + count_) % cap_] = v; ++count_; }
    T removeFront() { if (isEmpty()) throw UnderflowException("deque underflow"); T v = items_[front_]; front_ = (front_ + 1) % cap_; --count_; return v; }
    T removeRear()  { if (isEmpty()) throw UnderflowException("deque underflow"); --count_; return items_[(front_ + count_) % cap_]; }
    const T& peekFront() const { if (isEmpty()) throw UnderflowException("deque underflow"); return items_[front_]; }
    const T& peekRear() const { if (isEmpty()) throw UnderflowException("deque underflow"); return items_[(front_ + count_ - 1) % cap_]; }
    const T& at(std::size_t i) const { return items_[(front_ + i) % cap_]; }   // i = 0 is the front
    void clear() { front_ = count_ = 0; }
    // Sliding window: keep only the newest `cap_` items by dropping from the front when full.
    void pushRearSliding(const T& v) { if (isFull()) removeFront(); insertRear(v); }
private:
    std::size_t cap_, front_ = 0, count_ = 0;
    T* items_;
};

}  // namespace dsa
