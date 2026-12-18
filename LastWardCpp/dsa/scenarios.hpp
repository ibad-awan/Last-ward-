// scenarios.hpp - the applied problems from Lecture 13/16 built from the structures above (used by the demo and tests)
//   * emergency-room triage with a priority queue
//   * Shortest Job First scheduling and average waiting time (priority queue with a comparator class)
//   * OS job scheduling: a FIFO queue for real-time jobs + an SJF priority queue for normal jobs
//   * web-browser Back / Forward with two stacks
#pragma once
#include <string>
#include "heap.hpp"
#include "stack_queue.hpp"

namespace dsa {

struct Job { int id; int burst; int arrival = 0; bool realTime = false; };
struct ShortestFirst { bool operator()(const Job& a, const Job& b) const { return a.burst < b.burst; } };   // comparator class

// Non-pre-emptive SJF with all jobs present at time 0. Returns the average waiting time and fills `order`.
inline double sjfAverageWait(const DynArray<Job>& jobs, DynArray<int>& order) {
    PriorityQueue<Job, ShortestFirst> pq; for (const Job& j : jobs) pq.insert(j);
    order.clear(); double clock = 0, totalWait = 0;
    while (!pq.empty()) { Job j = pq.removeMin(); totalWait += clock; clock += j.burst; order.push_back(j.id); }
    return jobs.empty() ? 0.0 : totalWait / jobs.size();
}

// Real-time jobs (FIFO queue) always run before normal jobs (shortest first).
inline DynArray<int> schedule(const DynArray<Job>& jobs) {
    LinkedQueue<Job> realTime; PriorityQueue<Job, ShortestFirst> normal;
    for (const Job& j : jobs) { if (j.realTime) realTime.enqueue(j); else normal.insert(j); }
    DynArray<int> out; while (!realTime.isEmpty()) out.push_back(realTime.dequeue().id); while (!normal.empty()) out.push_back(normal.removeMin().id);
    return out;
}

struct Patient { std::string name; int severity; };      // 1 = most urgent
struct MostUrgent { bool operator()(const Patient& a, const Patient& b) const { return a.severity < b.severity; } };

class BrowserHistory {                                    // Back stack + Forward stack
public:
    explicit BrowserHistory(const std::string& home) : current_(home) {}
    void visit(const std::string& url) { back_.push(current_); current_ = url; while (!forward_.isEmpty()) forward_.pop(); }   // a new page clears Forward
    bool back() { if (back_.isEmpty()) return false; forward_.push(current_); current_ = back_.pop(); return true; }
    bool forward() { if (forward_.isEmpty()) return false; back_.push(current_); current_ = forward_.pop(); return true; }
    const std::string& current() const { return current_; }
private:
    LinkedStack<std::string> back_, forward_; std::string current_;
};

}  // namespace dsa
