// graph.hpp - GRAPHS
//   Lecture 18: vertices/edges, undirected/directed/weighted graphs, adjacency, degree, paths, cycles, connectivity,
//               adjacency LIST (array of linked lists) vs adjacency MATRIX (2-D array), sparse vs dense,
//               BFS with a queue (visited[], d[], pred[], shortest path, path reporting, BFS tree, level order),
//               minimum spanning tree
//   Lecture 20: Dijkstra's algorithm (cloud, distance labels, greedy, edge relaxation, priority queue of key-value entries)
//   Lecture 21: DFS (recursive RDFS, visited, pred[], backtracking, DFS tree, connectivity, cycle detection)
//   Lecture 22: connected components, directed graphs (indegree/outdegree, DAG), topological sort (zero-indegree queue)
#pragma once
#include <cmath>
#include <limits>
#include "common.hpp"
#include "dynarray.hpp"
#include "heap.hpp"
#include "lists.hpp"
#include "stack_queue.hpp"

namespace dsa {

constexpr double INF = std::numeric_limits<double>::infinity();

struct Edge {
    int to; double w;
    bool operator==(const Edge& o) const { return to == o.to; }
};
struct WeightedEdge { int u, v; double w; };

class Graph {
public:
    // withMatrix=false skips the O(V^2) adjacency matrix (used for the big tile graph: 2000+ vertices).
    explicit Graph(int n = 0, bool directed = false, bool withMatrix = true) { reset(n, directed, withMatrix); }

    void reset(int n, bool directed, bool withMatrix = true) {
        n_ = n; directed_ = directed; edges_ = 0; hasMatrix_ = withMatrix;
        adj_ = DynArray<LinkedList<Edge>>(static_cast<std::size_t>(n));
        indeg_ = DynArray<int>(static_cast<std::size_t>(n), 0);
        mat_ = DynArray<double>();
        if (withMatrix) mat_ = DynArray<double>(static_cast<std::size_t>(n) * n, INF);
    }

    int vertexCount() const { return n_; }
    int edgeCount() const { return edges_; }
    bool isDirected() const { return directed_; }

    void addEdge(int u, int v, double w = 1.0) {
        adj_[u].insertEnd(Edge{v, w});
        ++indeg_[v];
        if (hasMatrix_) mat_[idx(u, v)] = w;
        if (!directed_ && u != v) {
            adj_[v].insertEnd(Edge{u, w});
            ++indeg_[u];
            if (hasMatrix_) mat_[idx(v, u)] = w;
        }
        ++edges_;
    }
    const LinkedList<Edge>& neighbors(int v) const { return adj_[v]; }

    bool hasEdge(int u, int v) const {                         // O(1) with the matrix, O(deg) with the list
        if (hasMatrix_) return mat_[idx(u, v)] != INF;
        for (const Edge& e : adj_[u]) if (e.to == v) return true;
        return false;
    }
    double weight(int u, int v) const {
        if (hasMatrix_) return mat_[idx(u, v)];
        for (const Edge& e : adj_[u]) if (e.to == v) return e.w;
        return INF;
    }
    int outdegree(int v) const { return static_cast<int>(adj_[v].getLength()); }
    int indegree(int v) const { return indeg_[v]; }
    int degree(int v) const { return directed_ ? indegree(v) + outdegree(v) : outdegree(v); }
    int totalDegree() const { int s = 0; for (int v = 0; v < n_; ++v) s += degree(v); return s; }   // = 2E for undirected
    double density() const {
        double maxE = directed_ ? double(n_) * (n_ - 1) : double(n_) * (n_ - 1) / 2.0;
        return maxE > 0 ? edges_ / maxE : 0.0;
    }
    bool isSparse() const { return density() < 0.25; }
    // space: matrix O(V^2) vs list O(V + E)
    std::size_t matrixCells() const { return static_cast<std::size_t>(n_) * n_; }
    std::size_t listEntries() const { std::size_t s = 0; for (int v = 0; v < n_; ++v) s += adj_[v].getLength(); return s + n_; }

    // ------------------------------------- BFS (queue, FIFO) -------------------------------------
    // dist[v] = number of edges from src (-1 if unreachable), pred[v] = vertex we came from (-1 for src / unreachable).
    // If `stopAt` >= 0 the search ends as soon as that vertex is dequeued.
    void bfs(int src, DynArray<int>& dist, DynArray<int>& pred, int stopAt = -1) const {
        dist = DynArray<int>(n_, -1); pred = DynArray<int>(n_, -1);
        DynArray<char> visited(n_, 0);
        CircularQueue<int> q(static_cast<std::size_t>(n_) + 1);
        visited[src] = 1; dist[src] = 0; q.enqueue(src);
        while (!q.isEmpty()) {
            int u = q.dequeue();
            if (u == stopAt) return;
            for (const Edge& e : adj_[u]) {
                if (!visited[e.to]) { visited[e.to] = 1; dist[e.to] = dist[u] + 1; pred[e.to] = u; q.enqueue(e.to); }
            }
        }
    }
    // BFS visiting order = level-order traversal of the BFS tree
    DynArray<int> levelOrder(int src) const {
        DynArray<int> order, dist, pred; bfs(src, dist, pred);
        DynArray<int> byLevel;
        int maxd = 0; for (int v = 0; v < n_; ++v) maxd = std::max(maxd, dist[v]);
        for (int d = 0; d <= maxd; ++d) for (int v = 0; v < n_; ++v) if (dist[v] == d) byLevel.push_back(v);
        return byLevel;
    }

    // Path reporting from pred[]: walk back from dst to src pushing on a STACK, so popping gives src -> dst order.
    static DynArray<int> reportPath(const DynArray<int>& pred, int src, int dst) {
        DynArray<int> out;
        if (dst != src && pred[dst] < 0) return out;                      // unreachable
        LinkedStack<int> st;
        for (int v = dst; v != -1; v = pred[v]) { st.push(v); if (v == src) break; }
        while (!st.isEmpty()) out.push_back(st.pop());
        return out;
    }

    // ------------------------------------- DFS -------------------------------------
    // RDFS: the recursive version. Recursion = the call stack does the backtracking for us.
    void dfs(int src, DynArray<char>& visited, DynArray<int>& pred, DynArray<int>& order) const {
        visited = DynArray<char>(n_, 0); pred = DynArray<int>(n_, -1); order.clear();
        rdfs(src, visited, pred, order);
    }
    // The same traversal with our own explicit stack (what the recursion does behind the scenes).
    DynArray<int> dfsIterative(int src) const {
        DynArray<int> order; DynArray<char> visited(n_, 0);
        LinkedStack<int> st; st.push(src);
        while (!st.isEmpty()) {
            int u = st.pop();
            if (visited[u]) continue;
            visited[u] = 1; order.push_back(u);
            for (const Edge& e : adj_[u]) if (!visited[e.to]) st.push(e.to);
        }
        return order;
    }

    // connectivity: is every vertex reachable from vertex 0 (undirected graphs)?
    bool isConnected() const {
        if (n_ == 0) return true;
        DynArray<char> vis; DynArray<int> pred, order;
        dfs(0, vis, pred, order);
        return static_cast<int>(order.size()) == n_;
    }
    // Connected components: run DFS from every vertex that has no component yet. comp[v] = component number.
    int connectedComponents(DynArray<int>& comp) const {
        comp = DynArray<int>(n_, -1);
        int count = 0;
        DynArray<char> vis(n_, 0); DynArray<int> pred(n_, -1), order;
        for (int s = 0; s < n_; ++s) {
            if (vis[s]) continue;
            order.clear();
            rdfs(s, vis, pred, order);
            for (int v : order) comp[v] = count;
            ++count;
        }
        return count;
    }
    // Cycle detection. Undirected: DFS reaches an already-visited vertex that is not the parent.
    // Directed: DFS reaches a vertex that is still "in progress" on the recursion stack.
    bool hasCycle() const {
        DynArray<char> state(n_, 0);                        // 0 = new, 1 = in progress, 2 = finished
        for (int s = 0; s < n_; ++s) if (!state[s] && cycleFrom(s, -1, state)) return true;
        return false;
    }

    // ------------------------------------- Dijkstra -------------------------------------
    // Single-source shortest paths on a graph with non-negative weights.
    // The "cloud" is the set of finished vertices; we repeatedly add the closest outside vertex and RELAX its edges.
    // `stopAt` >= 0 ends the search once that vertex joins the cloud.
    void dijkstra(int src, DynArray<double>& dist, DynArray<int>& pred, int stopAt = -1) const {
        dist = DynArray<double>(n_, INF); pred = DynArray<int>(n_, -1);
        DynArray<char> inCloud(n_, 0);
        PriorityQueue<Entry, EntryLess> pq;                 // key = tentative distance, value = vertex
        dist[src] = 0; pq.insert(Entry{0.0, src});
        while (!pq.empty()) {
            Entry cur = pq.removeMin();
            int u = cur.v;
            if (inCloud[u]) continue;                       // stale entry (a shorter one was already processed)
            inCloud[u] = 1;
            if (u == stopAt) return;
            for (const Edge& e : adj_[u]) {
                double nd = dist[u] + e.w;                  // edge relaxation
                if (nd < dist[e.to]) { dist[e.to] = nd; pred[e.to] = u; pq.insert(Entry{nd, e.to}); }
            }
        }
    }

    // ------------------------------------- Topological sort (directed acyclic graphs) -------------------------------------
    // Repeatedly remove a vertex with indegree 0 (queue), decrementing the indegree of its out-neighbours.
    // Returns false if the graph has a directed cycle (no valid ordering exists).
    bool topologicalSort(DynArray<int>& order) const {
        order.clear();
        DynArray<int> indeg(n_, 0);
        for (int v = 0; v < n_; ++v) indeg[v] = indeg_[v];
        CircularQueue<int> q(static_cast<std::size_t>(n_) + 1);
        for (int v = 0; v < n_; ++v) if (indeg[v] == 0) q.enqueue(v);       // starting vertices
        while (!q.isEmpty()) {
            int u = q.dequeue(); order.push_back(u);
            for (const Edge& e : adj_[u]) if (--indeg[e.to] == 0) q.enqueue(e.to);
        }
        return static_cast<int>(order.size()) == n_;
    }

    // ------------------------------------- Minimum spanning tree (Prim, uses the heap) -------------------------------------
    // Returns the total weight of an MST of the component containing vertex 0 and fills `edges` with its edges.
    double primMST(DynArray<WeightedEdge>& edges) const {
        edges.clear();
        if (n_ == 0) return 0.0;
        DynArray<char> inTree(n_, 0);
        PriorityQueue<Cand, CandLess> pq;
        double total = 0;
        inTree[0] = 1;
        for (const Edge& e : adj_[0]) pq.insert(Cand{0, e.to, e.w});
        while (!pq.empty()) {
            Cand c = pq.removeMin();
            if (inTree[c.v]) continue;
            inTree[c.v] = 1; total += c.w; edges.push_back(WeightedEdge{c.u, c.v, c.w});
            for (const Edge& e : adj_[c.v]) if (!inTree[e.to]) pq.insert(Cand{c.v, e.to, e.w});
        }
        return total;
    }

private:
    int n_ = 0, edges_ = 0;
    bool directed_ = false, hasMatrix_ = true;
    DynArray<LinkedList<Edge>> adj_;      // adjacency LIST: one-dimensional array of linked lists
    DynArray<double> mat_;                // adjacency MATRIX: two-dimensional array stored row by row
    DynArray<int> indeg_;

    std::size_t idx(int u, int v) const { return static_cast<std::size_t>(u) * n_ + v; }

    struct Entry { double d; int v; };
    struct EntryLess { bool operator()(const Entry& a, const Entry& b) const { return a.d < b.d; } };
    struct Cand { int u, v; double w; };
    struct CandLess { bool operator()(const Cand& a, const Cand& b) const { return a.w < b.w; } };

    void rdfs(int u, DynArray<char>& visited, DynArray<int>& pred, DynArray<int>& order) const {
        visited[u] = 1; order.push_back(u);
        for (const Edge& e : adj_[u]) {
            if (!visited[e.to]) { pred[e.to] = u; rdfs(e.to, visited, pred, order); }   // recursive call; returning = backtracking
        }
    }
    bool cycleFrom(int u, int parent, DynArray<char>& state) const {
        state[u] = 1;
        bool skippedParent = false;
        for (const Edge& e : adj_[u]) {
            if (directed_) {
                if (state[e.to] == 1) return true;
                if (state[e.to] == 0 && cycleFrom(e.to, u, state)) return true;
            } else {
                if (e.to == parent && !skippedParent) { skippedParent = true; continue; }   // the edge we arrived by
                if (state[e.to] != 0) return true;
                if (cycleFrom(e.to, u, state)) return true;
            }
        }
        state[u] = 2;
        return false;
    }
};

}  // namespace dsa
