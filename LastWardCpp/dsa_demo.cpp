// dsa_demo.cpp - a console tour of every data structure in the game (no graphics needed).
//   g++ -std=c++17 -O2 dsa_demo.cpp -o dsa_demo && ./dsa_demo
#include <cstdio>
#include <string>
#include "dsa/dsa.hpp"
#include "game/diagnostics.hpp"
using namespace dsa;

static void head(const char* t) { std::printf("\n=== %s ===\n", t); }
template <class A> static std::string show(const A& a) { std::string s; for (auto v : a) s += std::to_string(v) + " "; return s; }

int main() {
    head("Lecture 7/8  Linked list: keys the player collected (insert end, sorted insert, delete by key)");
    LinkedList<int> keys; keys.insertEnd(3); keys.insertEnd(1); keys.insertFront(4);
    std::printf("list: %s (length %zu)\n", show(keys).c_str(), keys.getLength()); keys.removeByKey(1); std::printf("after removeByKey(1): %s\n", show(keys).c_str());
    LinkedList<int> sorted; for (int v : {5, 2, 8, 1}) sorted.insertSorted(v, [](int a, int b) { return a < b; }); std::printf("sorted insert: %s\n", show(sorted).c_str());

    head("Lecture 11  Doubly linked list: the route you walked (forward and backward)");
    DoublyLinkedList<int> route; for (int r : {0, 3, 5, 2}) route.addEnd(r);
    std::printf("forward : "); route.forward([](int r) { std::printf("%d ", r); }); std::printf("\nbackward: "); route.backward([](int r) { std::printf("%d ", r); }); std::printf("\n");

    head("Lecture 4/5  Stack ADT (array + linked implementation) and balanced brackets");
    LinkedStack<char> st; for (char c : std::string("abc")) st.push(c); std::printf("reverse 'abc' with a stack: "); while (!st.isEmpty()) std::printf("%c", st.pop()); std::printf("\n");
    for (const char* f : {"(122 + 7 * keys) * aggr", "(1 + 2", "[(1+2)*3]"}) std::printf("balanced(\"%s\") = %s\n", f, balancedBrackets(f) ? "yes" : "no");
    try { ArrayStack<int> s(1); s.push(1); s.push(2); } catch (const OverflowException& e) { std::printf("push on a full stack -> %s\n", e.what()); }
    try { LinkedStack<int> s; s.pop(); } catch (const UnderflowException& e) { std::printf("pop on an empty stack -> %s\n", e.what()); }

    head("Lecture 8/9  Queue, circular queue (modulo wrap-around), deque");
    CircularQueue<int> cq(3); cq.enqueue(1); cq.enqueue(2); cq.enqueue(3); std::printf("dequeue %d, ", cq.dequeue()); cq.enqueue(4); std::printf("enqueue 4 wraps around; order out: %d %d %d\n", cq.dequeue(), cq.dequeue(), cq.dequeue());
    Deque<int> dq(4); dq.insertRear(2); dq.insertFront(1); dq.insertRear(3); std::printf("deque front=%d rear=%d; sliding window keeps newest 4: ", dq.peekFront(), dq.peekRear()); for (int i = 4; i < 9; ++i) dq.pushRearSliding(i); for (std::size_t i = 0; i < dq.size(); ++i) std::printf("%d ", dq.at(i)); std::printf("\n");

    head("Lecture 10/16/17  Binary heap + priority queue (comparator class, bubble up/down, heap sort)");
    BinaryHeap<int> h; for (int v : {9, 4, 7, 1, 8, 2}) h.insert(v); std::printf("deleteMin order: "); while (!h.isEmpty()) { int m; h.deleteMin(m); std::printf("%d ", m); } std::printf("\n");
    BinaryHeap<int, Greater<int>> mx; for (int v : {9, 4, 7, 1, 8, 2}) mx.insert(v); std::printf("max-heap (Greater comparator) top: %d, height %d\n", mx.findMin(), mx.height());
    int arr[] = {5, 3, 9, 1, 7}; heapSort(arr, 5); std::printf("heapSort: "); for (int v : arr) std::printf("%d ", v); std::printf("\n");

    head("Lecture 14/15  Trees: BST, traversals, deletion, expression tree, decision tree, general tree");
    BST<int, int> bst; for (int k : {50, 30, 70, 20, 40, 60, 80}) bst.insert(k, 0);
    std::printf("inorder  : "); bst.inorder([](int k, int&) { std::printf("%d ", k); }); std::printf("\npreorder : "); bst.preorder([](int k, int&) { std::printf("%d ", k); }); std::printf("\npostorder: "); bst.postorder([](int k, int&) { std::printf("%d ", k); });
    bst.remove(50); std::printf("\nafter deleting the root (two children) inorder: "); bst.inorder([](int k, int&) { std::printf("%d ", k); }); std::printf("  height=%d\n", bst.height());
    ExprTree e("(122 + 7 * keys) * aggr"); Vars v; v.set("keys", 2); v.set("aggr", 1.2);
    std::printf("expression tree: infix  %s\n                 prefix %s\n                 postfix %s\n                 value (keys=2, aggr=1.2) = %.1f   [%d operators, %d operands, height %d]\n", e.toInfix().c_str(), e.toPrefix().c_str(), e.toPostfix().c_str(), e.evaluate(v), e.internalNodes(), e.externalNodes(), e.height());
    GeneralTree gt; auto* hosp = gt.setRoot("Hospital"); auto* nw = gt.addChild(hosp, "North Wing"); auto* n1 = gt.addChild(nw, "N1"); auto* cl = gt.addChild(n1, "closet");
    std::printf("general tree: depth(closet)=%d height(Hospital)=%d subtree(North Wing)=%zu isAncestor(Hospital,closet)=%d\n", GeneralTree::depth(cl), GeneralTree::height(hosp), GeneralTree::subtreeSize(nw), GeneralTree::isAncestor(hosp, cl));

    head("Lecture 18-22  Graphs: BFS, DFS, Dijkstra, components, topological sort, MST");
    Graph g(6, false); g.addEdge(0, 1, 7); g.addEdge(0, 2, 9); g.addEdge(0, 5, 14); g.addEdge(1, 2, 10); g.addEdge(1, 3, 15); g.addEdge(2, 3, 11); g.addEdge(2, 5, 2); g.addEdge(3, 4, 6); g.addEdge(4, 5, 9);
    DynArray<int> d, p; g.bfs(0, d, p); std::printf("BFS levels from 0: "); for (int x : d) std::printf("%d ", x); std::printf("   path 0->4 by fewest edges: "); for (int x : Graph::reportPath(p, 0, 4)) std::printf("%d ", x);
    DynArray<double> dd; DynArray<int> dp; g.dijkstra(0, dd, dp); std::printf("\nDijkstra distances from 0: "); for (double x : dd) std::printf("%.0f ", x); std::printf("  cheapest path 0->4: "); for (int x : Graph::reportPath(dp, 0, 4)) std::printf("%d ", x);
    DynArray<char> vis; DynArray<int> pr, order; g.dfs(0, vis, pr, order); std::printf("\nrecursive DFS order: %s\n", show(order).c_str());
    DynArray<WeightedEdge> mst; double mstW = g.primMST(mst); std::printf("Prim MST weight: %.0f   edges: %zu   density %.2f -> %s\n", mstW, mst.size(), g.density(), g.isSparse() ? "sparse" : "dense");
    Graph two(5, false); two.addEdge(0, 1); two.addEdge(2, 3); DynArray<int> comp; std::printf("connected components of a 5-vertex graph with 2 edges: %d\n", two.connectedComponents(comp));
    Graph dag(4, true); dag.addEdge(0, 1); dag.addEdge(0, 2); dag.addEdge(1, 3); dag.addEdge(2, 3); DynArray<int> topo; dag.topologicalSort(topo); std::printf("topological order of a DAG: %s\n", show(topo).c_str());

    head("Lecture 16  Huffman encoding");
    std::string text = "this is the monster brain saving routes: 0.97 0.00 1.50 0.00 0.00 0.97 "; for (int i = 0; i < 4; ++i) text += text;
    Huffman::Bytes raw, packed, back; for (char c : text) raw.push_back(static_cast<unsigned char>(c)); packed = Huffman::compress(raw); Huffman::decompress(packed, back);
    std::printf("%zu bytes -> %zu bytes (%.0f%%), decompress matches: %s\n", raw.size(), packed.size(), 100.0 * Huffman::ratio(raw.size(), packed.size()), back.size() == raw.size() ? "yes" : "NO");
    unsigned long f[256] = {0}; for (unsigned char c : raw) ++f[c]; Huffman hf; hf.build(f); std::printf("codes: ' '=%s  'e'=%s  'z'=%s\n", hf.codeOf(' ').c_str(), hf.codeOf('e').c_str(), f['z'] ? hf.codeOf('z').c_str() : "(none)");

    head("Lecture 5  Recursion and Lecture 2/12/13  Complexity");
    unsigned long long calls = 0, fib25 = fibRecursive(25, &calls); std::printf("factorial(10)=%llu  fib(25) recursive=%llu using %llu calls, iterative=%llu\n", factorial(10), fib25, calls, fibIterative(25));
    DynArray<std::string> bench; runSortBenchmark(bench, 6000); for (const std::string& l : bench) std::printf("%s\n", l.c_str());

    head("The same structures inside the game");
    Game game("/tmp/dsa_demo_brain.lwb", 7); game.startRun(); for (int i = 0; i < 120; ++i) game.update(1 / 60.0, Input());
    for (const std::string& l : dsaLines(game)) std::printf("%s\n", l.c_str());
    std::remove("/tmp/dsa_demo_brain.lwb");
    return 0;
}
