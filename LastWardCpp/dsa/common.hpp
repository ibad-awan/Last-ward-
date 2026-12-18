// common.hpp - shared helpers for the hand-built data structures
// (Lecture 17: Underflow Exception, Comparable data type, function objects)
#pragma once
#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>

namespace dsa {

struct UnderflowException : std::runtime_error {
    explicit UnderflowException(const std::string& what = "underflow") : std::runtime_error(what) {}
};
struct OverflowException : std::runtime_error {
    explicit OverflowException(const std::string& what = "overflow") : std::runtime_error(what) {}
};

// ---- Lecture 16: Comparator classes / function objects (overloading operator()) ----
template <class T> struct Less    { bool operator()(const T& a, const T& b) const { return a < b; } };
template <class T> struct Greater { bool operator()(const T& a, const T& b) const { return b < a; } };

template <class T> inline void swapValues(T& a, T& b) { T tmp = std::move(a); a = std::move(b); b = std::move(tmp); }

}  // namespace dsa
