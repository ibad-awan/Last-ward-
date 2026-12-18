// recursion.hpp - RECURSION and algorithm analysis examples
//   Lecture 5 : recursive function, base case vs recursive case, countdown, factorial, Fibonacci, multiplication of
//               natural numbers, recursive sum of an array, recursion vs iteration
//   Lecture 2/13: O(1), O(n), O(2^n) (naive Fibonacci), recursion call-stack SPACE O(n) vs iterative O(1)
#pragma once
#include <cstddef>

namespace dsa {

template <class F> void countdown(int n, F visit) { if (n < 0) return; visit(n); countdown(n - 1, visit); }     // base case: n < 0

inline unsigned long long factorial(unsigned n) { return n <= 1 ? 1ULL : n * factorial(n - 1); }              // O(n) time, O(n) stack
inline unsigned long long factorialIter(unsigned n) { unsigned long long r = 1; for (unsigned i = 2; i <= n; ++i) r *= i; return r; }   // O(n) time, O(1) space

inline unsigned long long fibRecursive(unsigned n, unsigned long long* calls = nullptr) {                       // O(2^n): recomputes sub-problems
    if (calls) ++*calls;
    return n < 2 ? n : fibRecursive(n - 1, calls) + fibRecursive(n - 2, calls);
}
inline unsigned long long fibIterative(unsigned n) {                                                            // O(n) time, O(1) space
    unsigned long long a = 0, b = 1;
    for (unsigned i = 0; i < n; ++i) { unsigned long long t = a + b; a = b; b = t; }
    return a;
}
inline long multiplyRec(long a, long b) { return b == 0 ? 0 : a + multiplyRec(a, b - 1); }                       // a*b = a + a*(b-1)
inline long sumArrayRec(const int* a, std::size_t n) { return n == 0 ? 0 : a[n - 1] + sumArrayRec(a, n - 1); }
inline long gcdRec(long a, long b) { return b == 0 ? a : gcdRec(b, a % b); }

}  // namespace dsa
