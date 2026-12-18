// huffman.hpp - HUFFMAN ENCODING (lossless data compression)
//   Lecture 16 part C: character frequency, build a tree by repeatedly joining the two lowest-frequency nodes
//   (a min-heap / priority queue), leaves = characters, internal nodes = merged frequencies, 0/1 on the edges give the
//   Huffman codes, encoding, decoding, compressed size and efficiency.
//   The game saves the monster's learned brain through this compressor.
#pragma once
#include <cstdint>
#include <string>
#include "common.hpp"
#include "dynarray.hpp"
#include "heap.hpp"

namespace dsa {

class Huffman {
public:
    using Bytes = DynArray<unsigned char>;

    struct Node {
        int sym; unsigned long freq; int order; Node *left, *right;
        Node(int s, unsigned long f, int o, Node* l = nullptr, Node* r = nullptr) : sym(s), freq(f), order(o), left(l), right(r) {}
    };
    struct NodeLess {                                              // comparator class: lowest frequency first, ties by creation order
        bool operator()(const Node* a, const Node* b) const { return a->freq != b->freq ? a->freq < b->freq : a->order < b->order; }
    };

    Huffman() = default;
    Huffman(const Huffman&) = delete;
    Huffman& operator=(const Huffman&) = delete;
    ~Huffman() { destroy(root_); }

    // Build the Huffman tree from a frequency table (256 entries) and derive the code of every symbol.
    void build(const unsigned long (&freq)[256]) {
        destroy(root_); root_ = nullptr;
        for (auto& c : code_) c.clear();
        BinaryHeap<Node*, NodeLess> heap;
        int order = 0, distinct = 0;
        for (int s = 0; s < 256; ++s) if (freq[s]) { heap.insert(new Node(s, freq[s], order++)); ++distinct; }
        order = 256;
        if (distinct == 0) return;
        if (distinct == 1) { root_ = new Node(-1, 0, order, nullptr, nullptr); Node* only = nullptr; heap.deleteMin(only); root_->left = only; root_->freq = only->freq; code_[only->sym] = "0"; return; }
        while (heap.size() > 1) {                                   // greedy: join the two rarest nodes
            Node *a = nullptr, *b = nullptr;
            heap.deleteMin(a); heap.deleteMin(b);
            heap.insert(new Node(-1, a->freq + b->freq, order++, a, b));
        }
        heap.deleteMin(root_);
        std::string path;
        assignCodes(root_, path);                                    // 0 on every left edge, 1 on every right edge
    }

    const std::string& codeOf(unsigned char s) const { return code_[s]; }

    // ---------------- file-format helpers: header = "LWH1" | u32 length | u16 distinct | (u8 sym, u32 freq)* | bits ----------------
    static Bytes compress(const Bytes& data) {
        unsigned long freq[256] = {0};
        for (unsigned char b : data) ++freq[b];
        Huffman h; h.build(freq);
        Bytes out;
        const char magic[4] = {'L', 'W', 'H', '1'};
        for (char c : magic) out.push_back(static_cast<unsigned char>(c));
        put32(out, static_cast<std::uint32_t>(data.size()));
        int distinct = 0; for (int s = 0; s < 256; ++s) if (freq[s]) ++distinct;
        out.push_back(static_cast<unsigned char>(distinct & 255)); out.push_back(static_cast<unsigned char>((distinct >> 8) & 255));
        for (int s = 0; s < 256; ++s) if (freq[s]) { out.push_back(static_cast<unsigned char>(s)); put32(out, static_cast<std::uint32_t>(freq[s])); }
        if (distinct > 1) {                                          // a single repeated symbol needs no bits at all
            unsigned char cur = 0; int nbits = 0;
            for (unsigned char b : data)
                for (char bit : h.code_[b]) {
                    cur = static_cast<unsigned char>((cur << 1) | (bit == '1' ? 1 : 0));
                    if (++nbits == 8) { out.push_back(cur); cur = 0; nbits = 0; }
                }
            if (nbits) out.push_back(static_cast<unsigned char>(cur << (8 - nbits)));
        }
        return out;
    }

    static bool decompress(const Bytes& in, Bytes& out) {
        out.clear();
        if (in.size() < 10 || in[0] != 'L' || in[1] != 'W' || in[2] != 'H' || in[3] != '1') return false;
        std::size_t p = 4;
        std::uint32_t total = get32(in, p); p += 4;
        int distinct = in[p] | (in[p + 1] << 8); p += 2;
        unsigned long freq[256] = {0};
        int onlySym = -1;
        for (int i = 0; i < distinct; ++i) {
            if (p + 5 > in.size()) return false;
            int s = in[p]; ++p; freq[s] = get32(in, p); p += 4; onlySym = s;
        }
        if (distinct == 0) return total == 0;
        if (distinct == 1) { for (std::uint32_t i = 0; i < total; ++i) out.push_back(static_cast<unsigned char>(onlySym)); return true; }
        Huffman h; h.build(freq);
        const Node* n = h.root_;
        std::size_t bitPos = 0;
        while (out.size() < total) {
            std::size_t byte = p + bitPos / 8;
            if (byte >= in.size()) { out.clear(); return false; }              // truncated / corrupt file
            int bit = (in[byte] >> (7 - bitPos % 8)) & 1; ++bitPos;
            n = bit ? n->right : n->left;
            if (!n) { out.clear(); return false; }
            if (n->sym >= 0) { out.push_back(static_cast<unsigned char>(n->sym)); n = h.root_; }
        }
        return true;
    }

    static double ratio(std::size_t original, std::size_t packed) { return original ? double(packed) / double(original) : 1.0; }

private:
    Node* root_ = nullptr;
    std::string code_[256];

    static void destroy(Node* n) { if (!n) return; destroy(n->left); destroy(n->right); delete n; }
    void assignCodes(const Node* n, std::string& path) {
        if (n->sym >= 0) { code_[n->sym] = path; return; }
        path.push_back('0'); assignCodes(n->left, path); path.pop_back();
        path.push_back('1'); assignCodes(n->right, path); path.pop_back();
    }
    static void put32(Bytes& b, std::uint32_t v) { for (int i = 0; i < 4; ++i) b.push_back(static_cast<unsigned char>((v >> (8 * i)) & 255)); }
    static std::uint32_t get32(const Bytes& b, std::size_t p) { return b[p] | (b[p + 1] << 8) | (b[p + 2] << 16) | (std::uint32_t(b[p + 3]) << 24); }
};

}  // namespace dsa
