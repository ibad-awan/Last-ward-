// sorting.hpp - SORTING, SEARCHING and ALGORITHM COMPLEXITY
//   Lecture 2 : Big-O / Big-Omega / Big-Theta, growth rates, best / average / worst case
//   Lecture 12/13: selection sort, bubble sort, insertion sort (quadratic), merge sort, quick sort (divide and conquer),
//                  heap sort, compare + swap, stability, empirical benchmarking with clock() / CLOCKS_PER_SEC
//   Every sort takes a comparator (function object), so the same code sorts numbers, records or strings.
#pragma once
#include <cstdlib>
#include <ctime>
#include <string>
#include "common.hpp"
#include "dynarray.hpp"
#include "heap.hpp"

namespace dsa {

// -------- O(n^2): selection sort - find the minimum of the unsorted part each pass; best = worst = O(n^2); not stable --------
template <class T, class Cmp = Less<T>>
void selectionSort(T* a, std::size_t n, Cmp cmp = Cmp()) {
    for (std::size_t i = 0; i + 1 < n; ++i) {
        std::size_t m = i;
        for (std::size_t j = i + 1; j < n; ++j) if (cmp(a[j], a[m])) m = j;
        if (m != i) swapValues(a[i], a[m]);
    }
}

// -------- O(n^2): bubble sort - swap neighbours; stops early when a pass makes no swap (best case O(n)); stable --------
template <class T, class Cmp = Less<T>>
void bubbleSort(T* a, std::size_t n, Cmp cmp = Cmp()) {
    for (std::size_t pass = 0; pass + 1 < n; ++pass) {
        bool swapped = false;
        for (std::size_t j = 0; j + 1 < n - pass; ++j)
            if (cmp(a[j + 1], a[j])) { swapValues(a[j], a[j + 1]); swapped = true; }
        if (!swapped) break;
    }
}

// -------- O(n^2): insertion sort - insert each element into the sorted prefix by shifting; great on small/nearly sorted data; stable --------
template <class T, class Cmp = Less<T>>
void insertionSort(T* a, std::size_t n, Cmp cmp = Cmp()) {
    for (std::size_t i = 1; i < n; ++i) {
        T key = std::move(a[i]);
        std::size_t j = i;
        while (j > 0 && cmp(key, a[j - 1])) { a[j] = std::move(a[j - 1]); --j; }
        a[j] = std::move(key);
    }
}

// -------- O(n log n): merge sort - split in halves, sort recursively, merge sorted halves in O(n) with temporary storage; stable --------
namespace detail {
template <class T, class Cmp>
void mergeRange(T* a, T* tmp, std::size_t lo, std::size_t hi, Cmp& cmp) {          // sorts a[lo, hi)
    if (hi - lo < 2) return;
    std::size_t mid = lo + (hi - lo) / 2;
    mergeRange(a, tmp, lo, mid, cmp);
    mergeRange(a, tmp, mid, hi, cmp);
    std::size_t i = lo, j = mid, k = lo;
    while (i < mid && j < hi) tmp[k++] = cmp(a[j], a[i]) ? std::move(a[j++]) : std::move(a[i++]);   // '<=' side wins ties -> stable
    while (i < mid) tmp[k++] = std::move(a[i++]);
    while (j < hi) tmp[k++] = std::move(a[j++]);
    for (std::size_t x = lo; x < hi; ++x) a[x] = std::move(tmp[x]);
}
template <class T, class Cmp>
void quickRange(T* a, long lo, long hi, Cmp& cmp) {                                  // sorts a[lo..hi]
    while (hi - lo > 12) {
        long mid = lo + (hi - lo) / 2;                                                // median-of-three pivot (split value)
        if (cmp(a[mid], a[lo])) swapValues(a[mid], a[lo]);
        if (cmp(a[hi], a[lo])) swapValues(a[hi], a[lo]);
        if (cmp(a[hi], a[mid])) swapValues(a[hi], a[mid]);
        T pivot = a[mid];
        long i = lo, j = hi;
        while (i <= j) {                                                              // partition: smaller | pivot | larger
            while (cmp(a[i], pivot)) ++i;
            while (cmp(pivot, a[j])) --j;
            if (i <= j) { swapValues(a[i], a[j]); ++i; --j; }
        }
        if (j - lo < hi - i) { quickRange(a, lo, j, cmp); lo = i; }                   // recurse on the smaller side first (O(log n) stack)
        else { quickRange(a, i, hi, cmp); hi = j; }
    }
    for (long i = lo + 1; i <= hi; ++i) {                                             // small ranges: insertion sort
        T key = std::move(a[i]); long j = i;
        while (j > lo && cmp(key, a[j - 1])) { a[j] = std::move(a[j - 1]); --j; }
        a[j] = std::move(key);
    }
}
}  // namespace detail

template <class T, class Cmp = Less<T>>
void mergeSort(T* a, std::size_t n, Cmp cmp = Cmp()) { if (n < 2) return; T* tmp = new T[n]; detail::mergeRange(a, tmp, 0, n, cmp); delete[] tmp; }

// -------- O(n log n) average, O(n^2) worst: quick sort - partition around a pivot; in place; not stable --------
template <class T, class Cmp = Less<T>>
void quickSort(T* a, std::size_t n, Cmp cmp = Cmp()) { if (n > 1) detail::quickRange(a, 0, static_cast<long>(n) - 1, cmp); }

// -------- O(n log n) always: heap sort - uses the binary heap; in place version below sinks into a max-heap shape --------
template <class T, class Cmp = Less<T>>
void heapSort(T* a, std::size_t n, Cmp cmp = Cmp()) {
    if (n < 2) return;
    auto sink = [&](std::size_t hole, std::size_t size) {            // bubble down inside a[0..size)
        T tmp = std::move(a[hole]);
        for (;;) {
            std::size_t child = 2 * hole + 1;
            if (child >= size) break;
            if (child + 1 < size && cmp(a[child], a[child + 1])) ++child;      // pick the LARGER child (max-heap)
            if (cmp(tmp, a[child])) a[hole] = std::move(a[child]); else break;
            hole = child;
        }
        a[hole] = std::move(tmp);
    };
    for (std::size_t i = n / 2; i-- > 0;) sink(i, n);                // buildHeap
    for (std::size_t end = n - 1; end > 0; --end) { swapValues(a[0], a[end]); sink(0, end); }   // move the max to the back, repair
}

// Heap sort the "textbook" way: put everything in the BinaryHeap and deleteMin repeatedly.
template <class T, class Cmp = Less<T>>
void heapSortWithHeap(T* a, std::size_t n, Cmp cmp = Cmp()) {
    DynArray<T> items; for (std::size_t i = 0; i < n; ++i) items.push_back(a[i]);
    BinaryHeap<T, Cmp> h(items, cmp);
    for (std::size_t i = 0; i < n; ++i) { T x; h.deleteMin(x); a[i] = x; }
}

template <class T, class Cmp = Less<T>>
bool isSorted(const T* a, std::size_t n, Cmp cmp = Cmp()) { for (std::size_t i = 1; i < n; ++i) if (cmp(a[i], a[i - 1])) return false; return true; }

// -------- Searching: O(n) linear vs O(log n) binary (needs a sorted array) --------
template <class T> long linearSearch(const T* a, std::size_t n, const T& key) { for (std::size_t i = 0; i < n; ++i) if (a[i] == key) return static_cast<long>(i); return -1; }
template <class T> long binarySearch(const T* a, std::size_t n, const T& key) {
    long lo = 0, hi = static_cast<long>(n) - 1;
    while (lo <= hi) { long mid = lo + (hi - lo) / 2; if (a[mid] == key) return mid; if (a[mid] < key) lo = mid + 1; else hi = mid - 1; }
    return -1;
}

// -------- Empirical benchmark (clock() / CLOCKS_PER_SEC), shown in the in-game F5 panel --------
template <class F> double timeSeconds(F f) { std::clock_t t0 = std::clock(); f(); return double(std::clock() - t0) / CLOCKS_PER_SEC; }

inline void runSortBenchmark(DynArray<std::string>& lines, std::size_t n = 6000) {
    lines.clear();
    DynArray<int> base; std::srand(12345);
    for (std::size_t i = 0; i < n; ++i) base.push_back(std::rand() % 100000);
    char buf[160];
    std::snprintf(buf, sizeof buf, "Sorting %zu random numbers (Lecture 12/13)  -  seconds", n); lines.push_back(buf);
    struct Row { const char* name; void (*fn)(int*, std::size_t, Less<int>); const char* big; };
    Row rows[] = {
        {"selection", &selectionSort<int, Less<int>>, "O(n^2)"}, {"bubble   ", &bubbleSort<int, Less<int>>, "O(n^2)"},
        {"insertion", &insertionSort<int, Less<int>>, "O(n^2)"}, {"merge    ", &mergeSort<int, Less<int>>, "O(n log n)"},
        {"quick    ", &quickSort<int, Less<int>>, "O(n log n)"}, {"heap     ", &heapSort<int, Less<int>>, "O(n log n)"}};
    for (auto& r : rows) {
        DynArray<int> work = base;
        double t = timeSeconds([&] { r.fn(work.begin(), work.size(), Less<int>()); });
        std::snprintf(buf, sizeof buf, "  %s  %-10s  %.4f s   %s", r.name, r.big, t, isSorted(work.begin(), work.size()) ? "sorted" : "WRONG");
        lines.push_back(buf);
    }
    DynArray<int> sorted = base; mergeSort(sorted.begin(), sorted.size());
    const int reps = 2000; long hits = 0;
    double tl = timeSeconds([&] { for (int i = 0; i < reps; ++i) hits += linearSearch(sorted.begin(), sorted.size(), base[i % n]) >= 0; });
    double tb = timeSeconds([&] { for (int i = 0; i < reps; ++i) hits += binarySearch(sorted.begin(), sorted.size(), base[i % n]) >= 0; });
    std::snprintf(buf, sizeof buf, "Searching, %d lookups:  linear O(n) %.4f s   binary O(log n) %.5f s", reps, tl, tb); lines.push_back(buf);
    (void)hits;
}

}  // namespace dsa
