// Unit tests for every data structure and algorithm. Build: g++ -std=c++17 -O2 -Wall -Wextra test_dsa.cpp -o test_dsa
#include <cstdio>
#include <cstdlib>
#include <string>
#include "../dsa/dsa.hpp"
using namespace dsa;

static int checks = 0, failed = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++failed; std::printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
#define THROWS(stmt, Ex) do { ++checks; bool ok = false; try { stmt; } catch (const Ex&) { ok = true; } if (!ok) { ++failed; std::printf("FAIL line %d: expected %s\n", __LINE__, #Ex); } } while (0)

int main() {
    // ---- DynArray
    { DynArray<int> a; for (int i = 0; i < 1000; ++i) a.push_back(i); CHECK(a.size() == 1000 && a[999] == 999 && a.capacity() >= 1000);
      a.eraseAt(0); CHECK(a[0] == 1 && a.size() == 999); a.insertAt(0, 42); CHECK(a[0] == 42 && a[1] == 1);
      DynArray<int> b = a; b[0] = -1; CHECK(a[0] == 42); DynArray<int> c = std::move(b); CHECK(c[0] == -1 && b.size() == 0);
      a.reverse(); CHECK(a[0] == 999); THROWS(DynArray<int>().pop_back(), UnderflowException); }
    // ---- LinkedList
    { LinkedList<int> l; CHECK(l.isEmpty()); l.insertEnd(2); l.insertEnd(4); l.insertFront(0); l.insertAt(1, 1); l.insertAt(3, 3);
      CHECK(l.getLength() == 5); for (int i = 0; i < 5; ++i) CHECK(l.retrieve(i) == i);
      CHECK(l.removeByKey(3) && !l.contains(3) && l.getLength() == 4); CHECK(l.removeAt(1) && l.retrieve(1) == 2);
      CHECK(l.removeEnd() && l.removeFront() && l.getLength() == 1 && l.retrieve(0) == 2); CHECK(!l.removeAt(5));
      LinkedList<int> s; auto lt = [](int a, int b) { return a < b; }; for (int v : {5, 1, 9, 3, 7, 3}) s.insertSorted(v, lt);
      int prev = -1; bool sorted = true; for (int v : s) { if (v < prev) sorted = false; prev = v; } CHECK(sorted && s.getLength() == 6);
      LinkedList<int> cp = s; cp.removeFront(); CHECK(cp.getLength() == 5 && s.getLength() == 6); }
    // ---- DoublyLinkedList
    { DoublyLinkedList<int> d; auto* n2 = d.addEnd(2); d.addFront(0); d.addBefore(n2, 1); d.addAfter(n2, 3); d.addEnd(4);
      std::string f, b; d.forward([&](int v) { f += char('0' + v); }); d.backward([&](int v) { b += char('0' + v); });
      CHECK(f == "01234" && b == "43210" && d.length() == 5);
      d.deleteNode(n2); d.deleteFirst(); d.deleteLast(); f.clear(); d.forward([&](int v) { f += char('0' + v); }); CHECK(f == "13" && d.length() == 2);
      d.deleteFirst(); d.deleteFirst(); CHECK(d.isEmpty() && d.back() == nullptr); }
    // ---- Stacks (both implementations through the ADT interface)
    { ArrayStack<int> as(3); LinkedStack<int> ls; StackADT<int>* ss[2] = {&as, &ls};
      for (auto* s : ss) { s->push(1); s->push(2); s->push(3); CHECK(s->peek() == 3 && s->size() == 3 && s->pop() == 3 && s->pop() == 2 && s->pop() == 1 && s->isEmpty()); THROWS(s->pop(), UnderflowException); }
      as.push(1); as.push(2); as.push(3); CHECK(as.isFull()); THROWS(as.push(4), OverflowException); }
    // ---- Queues
    { CircularQueue<int> cq(4); LinkedQueue<int> lq; QueueADT<int>* qs[2] = {&cq, &lq};
      for (auto* q : qs) { for (int i = 0; i < 4; ++i) q->enqueue(i); CHECK(q->peek() == 0 && q->dequeue() == 0 && q->dequeue() == 1); q->enqueue(4); q->enqueue(5);
        for (int e : {2, 3, 4, 5}) CHECK(q->dequeue() == e); CHECK(q->isEmpty()); THROWS(q->dequeue(), UnderflowException); }
      for (int i = 0; i < 4; ++i) cq.enqueue(i); CHECK(cq.isFull()); THROWS(cq.enqueue(9), OverflowException); }
    { Deque<int> d(4); d.insertRear(2); d.insertRear(3); d.insertFront(1); d.insertFront(0); CHECK(d.isFull() && d.peekFront() == 0 && d.peekRear() == 3);
      CHECK(d.removeRear() == 3 && d.removeFront() == 0 && d.size() == 2); d.pushRearSliding(7); d.pushRearSliding(8); d.pushRearSliding(9);
      CHECK(d.size() == 4 && d.at(0) == 2 && d.at(1) == 7 && d.peekRear() == 9); }
    // ---- BinaryHeap, comparator, PriorityQueue, heap sort
    { BinaryHeap<int> h; int vals[] = {9, 4, 7, 1, 8, 2, 6, 3, 5, 0}; for (int v : vals) { h.insert(v); CHECK(h.isHeap()); }
      CHECK(h.findMin() == 0 && h.size() == 10 && h.height() == 3); int prev = -1; bool ok = true; while (!h.isEmpty()) { int m; h.deleteMin(m); if (m < prev) ok = false; prev = m; }
      CHECK(ok); THROWS(h.findMin(), UnderflowException); THROWS(h.deleteMin(), UnderflowException);
      DynArray<int> init; for (int v : vals) init.push_back(v); BinaryHeap<int, Greater<int>> mx(init); CHECK(mx.isHeap() && mx.findMin() == 9);   // max-heap via Greater
      mx.makeEmpty(); CHECK(mx.isEmpty());
      std::string s1 = "b", s2 = "a"; BinaryHeap<std::string> hs; hs.insert(s1); hs.insert(std::move(s2)); CHECK(hs.findMin() == "a");   // lvalue + rvalue insert
      PriorityQueue<int, Greater<int>> pq; for (int v : vals) pq.insert(v); CHECK(pq.removeMin() == 9 && pq.removeMin() == 8);
      struct Job { int pri; int id; }; struct JobCmp { bool operator()(const Job& a, const Job& b) const { return a.pri < b.pri; } };
      PriorityQueue<Job, JobCmp> jq; jq.insert({1, 100}); jq.insert({1, 101}); jq.insert({0, 102}); jq.insert({1, 103});
      CHECK(jq.removeMin().id == 102 && jq.removeMin().id == 100 && jq.removeMin().id == 101 && jq.removeMin().id == 103); }   // FCFS among equals
    // ---- Expression tree, balanced brackets, infix->postfix
    { CHECK(balancedBrackets("(a+[b*c])/{d}") && !balancedBrackets("(a+b") && !balancedBrackets("(a+b]") && !balancedBrackets("a+b)"));
      ExprTree t("(122 + 7 * keys) * aggr"); Vars v; v.set("keys", 2); v.set("aggr", 1.5);
      CHECK(std::abs(t.evaluate(v) - (122 + 14) * 1.5) < 1e-9);
      CHECK(t.toPostfix() == "122 7 keys * + aggr *" && t.toPrefix() == "* + 122 * 7 keys aggr" && t.toInfix() == "(122 + (7 * keys)) * aggr");
      CHECK(t.externalNodes() == 4 && t.internalNodes() == 3 && t.externalNodes() == t.internalNodes() + 1 && t.height() == 3);
      ExprTree e("2 ^ 3 ^ 2 - -4"); CHECK(std::abs(e.evaluate() - 516.0) < 1e-9);          // right-assoc power, unary minus
      ExprTree p("10 - 4 - 3"); CHECK(p.evaluate() == 3.0);                                // left associativity
      THROWS(ExprTree("(1+2"), std::invalid_argument); THROWS(ExprTree("1 +"), std::invalid_argument); THROWS(ExprTree("1 $ 2"), std::invalid_argument);
      ExprTree z("1 / x"); Vars zv; zv.set("x", 0); THROWS(z.evaluate(zv), std::domain_error); THROWS(t.evaluate(), std::invalid_argument); }
    // ---- BST
    { BST<int, std::string> b; int keys[] = {50, 30, 70, 20, 40, 60, 80, 35, 45}; for (int k : keys) CHECK(b.insert(k, "v" + std::to_string(k)));
      CHECK(!b.insert(40, "again") && *b.find(40) == "again" && b.size() == 9 && b.find(99) == nullptr);
      CHECK(*b.findMin() == 20 && *b.findMax() == 80 && b.height() == 3);
      std::string io, pre, post; b.inorder([&](int k, std::string&) { io += std::to_string(k) + " "; }); b.preorder([&](int k, std::string&) { pre += std::to_string(k) + " "; }); b.postorder([&](int k, std::string&) { post += std::to_string(k) + " "; });
      CHECK(io == "20 30 35 40 45 50 60 70 80 " && pre == "50 30 20 40 35 45 70 60 80 " && post == "20 35 45 40 30 60 80 70 50 ");
      CHECK(b.remove(20) && !b.contains(20));                         // leaf
      CHECK(b.remove(30) && b.contains(35) && b.contains(40));        // one child (20 gone) -> splice
      CHECK(b.remove(50) && *b.findMin() == 35 && b.contains(60));    // two children -> successor 60 takes the root
      CHECK(!b.remove(1234)); io.clear(); b.inorder([&](int k, std::string&) { io += std::to_string(k) + " "; }); CHECK(io == "35 40 45 60 70 80 ");
      CHECK(b.externalNodes() + b.internalNodes() == b.size()); BST<int, int> empty; CHECK(empty.height() == -1 && empty.findMin() == nullptr); }
    // ---- Decision tree
    { struct C { int x; }; enum A { SMALL, MID, BIG }; DecisionTree<C, A> dt;
      auto* leafS = dt.decision("small", SMALL); auto* leafM = dt.decision("mid", MID); auto* leafB = dt.decision("big", BIG);
      auto* q2 = dt.question("x>5?", [](const C& c) { return c.x > 5; }, leafB, leafM);
      auto* q1 = dt.question("x>0?", [](const C& c) { return c.x > 0; }, q2, leafS); dt.setRoot(q1);
      DynArray<const char*> trail; CHECK(dt.decide(C{9}, &trail) == BIG && trail.size() == 3 && dt.decide(C{3}) == MID && dt.decide(C{-1}) == SMALL);
      CHECK(dt.isProper() && dt.internalNodes() == 2 && dt.externalNodes() == 3 && dt.externalNodes() == dt.internalNodes() + 1 && dt.height() == 2); }
    // ---- General tree
    { GeneralTree t; auto* h = t.setRoot("Hospital"); auto* a = t.addChild(h, "North", 1); auto* b2 = t.addChild(h, "South", 2); auto* r1 = t.addChild(a, "N1", 10); auto* r2 = t.addChild(a, "N2", 11); auto* c = t.addChild(r1, "Closet", 100);
      CHECK(GeneralTree::isRoot(h) && GeneralTree::isLeaf(c) && GeneralTree::isInternal(a) && GeneralTree::depth(c) == 3 && GeneralTree::height(h) == 3 && GeneralTree::height(c) == 0);
      CHECK(GeneralTree::subtreeSize(h) == 6 && GeneralTree::subtreeSize(a) == 4 && GeneralTree::childCount(a) == 2 && GeneralTree::isAncestor(h, c) && GeneralTree::isAncestor(a, c) && !GeneralTree::isAncestor(b2, c));
      CHECK(GeneralTree::areSiblings(r1, r2) && !GeneralTree::areSiblings(r1, b2) && GeneralTree::ancestors(c).size() == 3 && t.findByTag(11) == r2 && t.findByName("South") == b2 && t.findByTag(99) == nullptr);
      std::string pre, post; t.preorder([&](GeneralTree::Node* n) { pre += n->name + " "; }); t.postorder([&](GeneralTree::Node* n) { post += n->name + " "; });
      CHECK(pre == "Hospital North N1 Closet N2 South " && post == "Closet N1 N2 North South Hospital "); }
    // ---- Graph: undirected weighted
    { Graph g(7, false);  // two components: 0-1-2-3 (with shortcut 0-3) and 4-5, plus lone 6
      g.addEdge(0, 1, 4); g.addEdge(1, 2, 1); g.addEdge(2, 3, 1); g.addEdge(0, 3, 10); g.addEdge(4, 5, 2);
      CHECK(g.vertexCount() == 7 && g.edgeCount() == 5 && g.hasEdge(1, 0) && !g.hasEdge(0, 2) && g.weight(0, 3) == 10 && g.degree(1) == 2 && g.totalDegree() == 10 && g.isSparse());
      DynArray<int> d, p; g.bfs(0, d, p); CHECK(d[3] == 1 && d[2] == 2 && d[4] == -1); auto path = Graph::reportPath(p, 0, 2); CHECK(path.size() == 3 && path[0] == 0 && path[2] == 2);
      CHECK(Graph::reportPath(p, 0, 5).size() == 0 && Graph::reportPath(p, 0, 0).size() == 1);
      DynArray<double> dd; DynArray<int> dp; g.dijkstra(0, dd, dp); CHECK(dd[3] == 6 && dd[2] == 5 && dd[4] == INF); auto dpath = Graph::reportPath(dp, 0, 3); CHECK(dpath.size() == 4 && dpath[1] == 1);   // 0-1-2-3 beats direct 10
      DynArray<char> vis; DynArray<int> pr, order; g.dfs(0, vis, pr, order); CHECK(order.size() == 4 && order[0] == 0); CHECK(g.dfsIterative(0).size() == 4);
      DynArray<int> comp; CHECK(g.connectedComponents(comp) == 3 && comp[0] == comp[3] && comp[4] == comp[5] && comp[0] != comp[4] && comp[6] != comp[4]); CHECK(!g.isConnected());
      CHECK(g.hasCycle());                                              // 0-1-2-3-0
      DynArray<WeightedEdge> mst; Graph h(4, false); h.addEdge(0, 1, 1); h.addEdge(1, 2, 2); h.addEdge(2, 3, 3); h.addEdge(0, 3, 9); h.addEdge(0, 2, 7);
      CHECK(h.primMST(mst) == 6.0 && mst.size() == 3); CHECK(h.hasCycle()); Graph tree(3, false); tree.addEdge(0, 1); tree.addEdge(1, 2); CHECK(!tree.hasCycle() && tree.isConnected()); }
    // ---- Graph: directed (DAG, topological sort)
    { Graph g(6, true); g.addEdge(5, 2); g.addEdge(5, 0); g.addEdge(4, 0); g.addEdge(4, 1); g.addEdge(2, 3); g.addEdge(3, 1);
      DynArray<int> order; CHECK(g.topologicalSort(order) && order.size() == 6 && !g.hasCycle() && g.indegree(1) == 2 && g.outdegree(5) == 2 && g.degree(0) == 2);
      int posn[6]; for (std::size_t i = 0; i < order.size(); ++i) posn[order[i]] = static_cast<int>(i);
      CHECK(posn[5] < posn[2] && posn[2] < posn[3] && posn[3] < posn[1] && posn[4] < posn[0]);
      g.addEdge(1, 5); CHECK(!g.topologicalSort(order) && g.hasCycle()); }
    // ---- Graph without matrix still answers hasEdge via the list
    { Graph g(2000, false, false); for (int i = 0; i + 1 < 2000; ++i) g.addEdge(i, i + 1); CHECK(g.hasEdge(10, 11) && !g.hasEdge(10, 12) && g.matrixCells() == 4000000 && g.listEntries() < 10000);
      DynArray<int> d, p; g.bfs(0, d, p, 1999); CHECK(d[1999] == 1999); }
    // ---- Sorting: all six algorithms on several shapes, plus stability
    { std::srand(7); const std::size_t sizes[] = {0, 1, 2, 3, 17, 100, 1500};
      for (std::size_t n : sizes) for (int shape = 0; shape < 4; ++shape) {
          DynArray<int> base; for (std::size_t i = 0; i < n; ++i) base.push_back(shape == 0 ? std::rand() % 50 : shape == 1 ? int(i) : shape == 2 ? int(n - i) : 7);
          DynArray<int> expect = base; if (n > 1) { insertionSort(expect.begin(), n); }
          void (*fns[])(int*, std::size_t, Less<int>) = {&selectionSort<int, Less<int>>, &bubbleSort<int, Less<int>>, &insertionSort<int, Less<int>>, &mergeSort<int, Less<int>>, &quickSort<int, Less<int>>, &heapSort<int, Less<int>>, &heapSortWithHeap<int, Less<int>>};
          for (auto fn : fns) { DynArray<int> w = base; fn(w.begin(), n, Less<int>()); bool same = isSorted(w.begin(), n); for (std::size_t i = 0; i < n; ++i) same = same && w[i] == expect[i]; CHECK(same); } }
      struct R { int key, id; }; struct RC { bool operator()(const R& a, const R& b) const { return a.key < b.key; } };
      R r[] = {{2, 0}, {1, 1}, {2, 2}, {1, 3}, {2, 4}, {1, 5}}; R m[6], bb[6], ins[6]; for (int i = 0; i < 6; ++i) m[i] = bb[i] = ins[i] = r[i];
      mergeSort(m, 6, RC()); bubbleSort(bb, 6, RC()); insertionSort(ins, 6, RC());
      auto stable = [](R* a) { return a[0].id == 1 && a[1].id == 3 && a[2].id == 5 && a[3].id == 0 && a[4].id == 2 && a[5].id == 4; }; CHECK(stable(m) && stable(bb) && stable(ins));
      int s[] = {1, 3, 5, 7, 9, 11}; CHECK(binarySearch(s, 6, 7) == 3 && binarySearch(s, 6, 4) == -1 && linearSearch(s, 6, 11) == 5 && linearSearch(s, 6, 2) == -1); }
    // ---- Huffman
    { auto roundtrip = [&](const std::string& s) { Huffman::Bytes in; for (char c : s) in.push_back(static_cast<unsigned char>(c)); auto packed = Huffman::compress(in); Huffman::Bytes out; bool ok = Huffman::decompress(packed, out);
          bool same = ok && out.size() == in.size(); for (std::size_t i = 0; same && i < in.size(); ++i) same = in[i] == out[i]; return std::make_pair(same, packed.size()); };
      CHECK(roundtrip("").first); CHECK(roundtrip("a").first); CHECK(roundtrip("aaaaaaaaaa").first); CHECK(roundtrip("ab").first); CHECK(roundtrip("abracadabra alakazam").first);
      std::string big; for (int i = 0; i < 400; ++i) big += "0.25 0.00 1.50 0.75 \n"; auto r = roundtrip(big); CHECK(r.first && r.second < big.size() / 2);
      std::string bin; for (int i = 0; i < 3000; ++i) bin += char(std::rand() % 256); CHECK(roundtrip(bin).first);
      unsigned long f[256] = {0}; f['a'] = 45; f['b'] = 13; f['c'] = 12; f['d'] = 16; f['e'] = 9; f['f'] = 5; Huffman h; h.build(f);   // classic textbook example
      CHECK(h.codeOf('a').size() == 1 && h.codeOf('f').size() == 4 && h.codeOf('e').size() == 4 && h.codeOf('b').size() == 3);
      unsigned long bits = 0; for (int s = 0; s < 256; ++s) bits += f[s] * h.codeOf(static_cast<unsigned char>(s)).size(); CHECK(bits == 224);   // 224 bits vs 300 fixed 3-bit
      Huffman::Bytes in, out; for (char c : std::string("hello hello hello")) in.push_back(c); auto packed = Huffman::compress(in); Huffman::Bytes cut; for (std::size_t i = 0; i + 2 < packed.size(); ++i) cut.push_back(packed[i]);
      CHECK(!Huffman::decompress(cut, out)); Huffman::Bytes junk; for (int i = 0; i < 20; ++i) junk.push_back(1); CHECK(!Huffman::decompress(junk, out)); }
    // ---- Recursion
    { std::string c; countdown(3, [&](int n) { c += char('0' + n); }); CHECK(c == "3210"); CHECK(factorial(0) == 1 && factorial(5) == 120 && factorial(10) == factorialIter(10) && factorial(20) == 2432902008176640000ULL);
      unsigned long long calls = 0; CHECK(fibRecursive(20, &calls) == 6765 && fibIterative(20) == 6765 && calls == 21891 && fibIterative(90) == 2880067194370816120ULL);   // 21891 calls for fib(20): exponential growth
      CHECK(multiplyRec(7, 6) == 42 && gcdRec(48, 18) == 6); int arr[] = {1, 2, 3, 4}; CHECK(sumArrayRec(arr, 4) == 10); }
    // ---- tree shapes, binary-tree properties, duplicates, sorted-list priority queue, scenarios
    { BST<int, int> full; for (int k : {4, 2, 6, 1, 3, 5, 7}) full.insert(k, 0);
      CHECK(full.isStrictlyBinary() && full.isBalanced() && full.isComplete() && full.height() == 2 && full.size() <= maxNodesOfHeight(2));
      BST<int, int> chain; for (int k : {1, 2, 3, 4}) chain.insert(k, 0);
      CHECK(!chain.isBalanced() && !chain.isStrictlyBinary() && !chain.isComplete() && chain.height() == 3);
      BST<int, int> notComplete; for (int k : {4, 2, 6, 1, 7}) notComplete.insert(k, 0); CHECK(!notComplete.isComplete() && notComplete.isBalanced());
      BST<int, int> left; for (int k : {4, 2, 6, 1}) left.insert(k, 0); CHECK(left.isComplete());
      BST<int, int> e; CHECK(e.isBalanced() && e.isComplete() && e.isStrictlyBinary());
      CHECK(maxNodesAtLevel(3) == 8 && maxNodesOfHeight(3) == 15 && minHeightForNodes(1) == 0 && minHeightForNodes(7) == 2 && minHeightForNodes(8) == 3);
      DynArray<int> v; for (int x : {3, 1, 3, 2, 1, 3, 9}) v.push_back(x); DynArray<int> d = findDuplicates(v); CHECK(d.size() == 2 && d[0] == 3 && d[1] == 1);
      SortedListPriorityQueue<int> sp; PriorityQueue<int> hp; for (int x : {5, 2, 8, 2, 9, 1}) { sp.insert(x); hp.insert(x); }
      bool same = true; while (!sp.empty()) same = same && sp.removeMin() == hp.removeMin(); CHECK(same && hp.empty());
      THROWS(sp.removeMin(), UnderflowException);
      DynArray<Job> jobs; for (int b : {6, 8, 7, 3}) jobs.push_back(Job{int(jobs.size()) + 1, b}); DynArray<int> order;
      CHECK(sjfAverageWait(jobs, order) == 7.0 && order[0] == 4 && order[1] == 1 && order[2] == 3 && order[3] == 2);      // classic: waits 0,3,9,16 -> 7
      DynArray<Job> mix; mix.push_back(Job{1, 9, 0, false}); mix.push_back(Job{2, 5, 0, true}); mix.push_back(Job{3, 2, 0, false}); mix.push_back(Job{4, 7, 0, true});
      DynArray<int> sch = schedule(mix); CHECK(sch.size() == 4 && sch[0] == 2 && sch[1] == 4 && sch[2] == 3 && sch[3] == 1);
      PriorityQueue<Patient, MostUrgent> er; er.insert({"sprain", 4}); er.insert({"cardiac", 1}); er.insert({"fever", 3}); er.insert({"broken arm", 3});
      CHECK(er.removeMin().name == "cardiac" && er.removeMin().name == "fever" && er.removeMin().name == "broken arm" && er.removeMin().name == "sprain");
      BrowserHistory br("home"); br.visit("a"); br.visit("b"); CHECK(br.current() == "b" && br.back() && br.current() == "a" && br.back() && br.current() == "home" && !br.back());
      CHECK(br.forward() && br.current() == "a"); br.visit("c"); CHECK(!br.forward() && br.back() && br.current() == "a"); }

    // ---- benchmark helper runs and reports sorted results
    { DynArray<std::string> lines; runSortBenchmark(lines, 1500); CHECK(lines.size() == 8); for (std::size_t i = 1; i <= 6; ++i) CHECK(lines[i].find("sorted") != std::string::npos); }

    std::printf("%d checks, %d failed\n", checks, failed);
    std::printf(failed ? "DSA TESTS FAILED\n" : "DSA TESTS PASSED\n");
    return failed ? 1 : 0;
}
