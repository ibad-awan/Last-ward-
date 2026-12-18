// dynarray.hpp - DYNAMIC ARRAY (our own "vector").
// Lecture 3: arrays / contiguous memory / indexing      Lecture 17: dynamic array resizing, capacity, size
#pragma once
#include "common.hpp"

namespace dsa {

template <class T>
class DynArray {
public:
    DynArray() = default;
    explicit DynArray(std::size_t n, const T& fill = T()) { for (std::size_t i = 0; i < n; ++i) push_back(fill); }
    DynArray(const DynArray& o) { reserve(o.size_); for (std::size_t i = 0; i < o.size_; ++i) push_back(o.data_[i]); }
    DynArray(DynArray&& o) noexcept : data_(o.data_), size_(o.size_), cap_(o.cap_) { o.data_ = nullptr; o.size_ = o.cap_ = 0; }
    DynArray& operator=(const DynArray& o) { if (this != &o) { clear(); reserve(o.size_); for (std::size_t i = 0; i < o.size_; ++i) push_back(o.data_[i]); } return *this; }
    DynArray& operator=(DynArray&& o) noexcept {
        if (this != &o) { delete[] data_; data_ = o.data_; size_ = o.size_; cap_ = o.cap_; o.data_ = nullptr; o.size_ = o.cap_ = 0; }
        return *this;
    }
    ~DynArray() { delete[] data_; }

    std::size_t size() const { return size_; }
    std::size_t capacity() const { return cap_; }
    bool empty() const { return size_ == 0; }

    T& operator[](std::size_t i) { return data_[i]; }
    const T& operator[](std::size_t i) const { return data_[i]; }
    T& at(std::size_t i) { if (i >= size_) throw std::out_of_range("DynArray::at"); return data_[i]; }
    T& back() { if (!size_) throw UnderflowException("DynArray empty"); return data_[size_ - 1]; }
    const T& back() const { if (!size_) throw UnderflowException("DynArray empty"); return data_[size_ - 1]; }

    // Dynamic Array Resizing: when full, allocate double the space, move everything across (amortised O(1) push).
    void reserve(std::size_t want) {
        if (want <= cap_) return;
        T* bigger = new T[want];
        for (std::size_t i = 0; i < size_; ++i) bigger[i] = std::move(data_[i]);
        delete[] data_;
        data_ = bigger;
        cap_ = want;
    }
    void push_back(const T& v) { if (size_ == cap_) reserve(cap_ ? cap_ * 2 : 4); data_[size_++] = v; }
    void push_back(T&& v)      { if (size_ == cap_) reserve(cap_ ? cap_ * 2 : 4); data_[size_++] = std::move(v); }
    void pop_back() { if (!size_) throw UnderflowException("DynArray empty"); --size_; }
    void clear() { size_ = 0; }
    void insertAt(std::size_t pos, const T& v) {                // O(n): shift right
        if (pos > size_) throw std::out_of_range("insertAt");
        push_back(v);
        for (std::size_t i = size_ - 1; i > pos; --i) data_[i] = std::move(data_[i - 1]);
        data_[pos] = v;
    }
    void eraseAt(std::size_t pos) {                               // O(n): shift left
        if (pos >= size_) throw std::out_of_range("eraseAt");
        for (std::size_t i = pos; i + 1 < size_; ++i) data_[i] = std::move(data_[i + 1]);
        --size_;
    }
    void reverse() { for (std::size_t i = 0, j = size_; i + 1 < j; ++i, --j) swapValues(data_[i], data_[j - 1]); }

    T* begin() { return data_; }
    T* end() { return data_ + size_; }
    const T* begin() const { return data_; }
    const T* end() const { return data_ + size_; }

private:
    T* data_ = nullptr;
    std::size_t size_ = 0, cap_ = 0;
};

}  // namespace dsa
