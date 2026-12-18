// expr.hpp - STACK APPLICATIONS + BINARY EXPRESSION TREE
//   Lecture 4 : symbol balancing (balanced parentheses) with a stack
//   Lecture 14/15: binary tree, Binary Expression Tree (BET), internal vs external nodes,
//                  prefix / infix / postfix expressions, preorder / inorder / postorder traversal, recursive traversal
//   The game uses it for its tuning formulas, e.g. "(122 + 7 * keys) * aggr" is parsed once into a tree and
//   evaluated every frame.
#pragma once
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <string>
#include "common.hpp"
#include "dynarray.hpp"
#include "lists.hpp"
#include "stack_queue.hpp"

namespace dsa {

// ---- Symbol balancing: every opener must be closed by the matching closer, in the right order ----
inline bool balancedBrackets(const std::string& s) {
    ArrayStack<char> st(s.size() + 1);
    for (char c : s) {
        if (c == '(' || c == '[' || c == '{') st.push(c);
        else if (c == ')' || c == ']' || c == '}') {
            if (st.isEmpty()) return false;
            char o = st.pop();
            if ((c == ')' && o != '(') || (c == ']' && o != '[') || (c == '}' && o != '{')) return false;
        }
    }
    return st.isEmpty();
}

struct Token {
    enum Kind { Num, Var, Op, LParen, RParen } kind = Num;
    double num = 0;
    std::string text;
};

// variables used by a formula (a tiny linked list of name -> value)
class Vars {
    struct Item { std::string name; double value; bool operator==(const Item& o) const { return name == o.name; } };
public:
    void set(const std::string& n, double v) {
        for (auto& it : list_) if (it.name == n) { it.value = v; return; }
        list_.insertEnd(Item{n, v});
    }
    double get(const std::string& n) const {
        for (auto& it : list_) if (it.name == n) return it.value;
        throw std::invalid_argument("unknown variable: " + n);
    }
private:
    LinkedList<Item> list_;
};

inline DynArray<Token> tokenize(const std::string& s) {
    DynArray<Token> out;
    std::size_t i = 0;
    bool expectOperand = true;                    // at the start / after an operator or '(' a '-' means "negative"
    while (i < s.size()) {
        char c = s[i];
        if (std::isspace(static_cast<unsigned char>(c))) { ++i; continue; }
        Token t;
        if (std::isdigit(static_cast<unsigned char>(c)) || c == '.') {
            std::size_t j = i; while (j < s.size() && (std::isdigit(static_cast<unsigned char>(s[j])) || s[j] == '.')) ++j;
            t.kind = Token::Num; t.num = std::atof(s.substr(i, j - i).c_str()); t.text = s.substr(i, j - i);
            i = j; expectOperand = false;
        } else if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
            std::size_t j = i; while (j < s.size() && (std::isalnum(static_cast<unsigned char>(s[j])) || s[j] == '_')) ++j;
            t.kind = Token::Var; t.text = s.substr(i, j - i);
            i = j; expectOperand = false;
        } else if (c == '(') { t.kind = Token::LParen; t.text = "("; ++i; expectOperand = true; }
        else if (c == ')') { t.kind = Token::RParen; t.text = ")"; ++i; expectOperand = false; }
        else if (c == '+' || c == '-' || c == '*' || c == '/' || c == '^') {
            if (c == '-' && expectOperand) {              // unary minus  ->  (-1) * operand   (binds tighter than + and -)
                Token neg; neg.kind = Token::Num; neg.num = -1; neg.text = "-1"; out.push_back(neg);
                c = '*';
            }
            t.kind = Token::Op; t.text = std::string(1, c); ++i; expectOperand = true;
        } else throw std::invalid_argument(std::string("bad character in formula: ") + c);
        out.push_back(t);
    }
    return out;
}

inline int precedence(const std::string& op) { return (op == "^") ? 3 : (op == "*" || op == "/") ? 2 : 1; }

// Infix -> Postfix (shunting-yard) using a stack of operators
inline DynArray<Token> infixToPostfix(const DynArray<Token>& in) {
    DynArray<Token> out;
    ArrayStack<Token> ops(in.size() + 1);
    for (const Token& t : in) {
        if (t.kind == Token::Num || t.kind == Token::Var) out.push_back(t);
        else if (t.kind == Token::LParen) ops.push(t);
        else if (t.kind == Token::RParen) {
            while (!ops.isEmpty() && ops.peek().kind != Token::LParen) out.push_back(ops.pop());
            if (ops.isEmpty()) throw std::invalid_argument("unbalanced ')'");
            ops.pop();
        } else {
            while (!ops.isEmpty() && ops.peek().kind == Token::Op &&
                   (precedence(ops.peek().text) > precedence(t.text) || (precedence(ops.peek().text) == precedence(t.text) && t.text != "^")))
                out.push_back(ops.pop());
            ops.push(t);
        }
    }
    while (!ops.isEmpty()) {
        Token t = ops.pop();
        if (t.kind == Token::LParen) throw std::invalid_argument("unbalanced '('");
        out.push_back(t);
    }
    return out;
}

// ---------------------------------- Binary Expression Tree ----------------------------------
class ExprTree {
public:
    struct Node { Token tok; Node *left = nullptr, *right = nullptr; };

    ExprTree() = default;
    explicit ExprTree(const std::string& infix) { parse(infix); }
    ExprTree(const ExprTree&) = delete;
    ExprTree& operator=(const ExprTree&) = delete;
    ~ExprTree() { destroy(root_); }

    void parse(const std::string& infix) {
        if (!balancedBrackets(infix)) throw std::invalid_argument("formula has unbalanced brackets: " + infix);
        destroy(root_); root_ = nullptr;
        DynArray<Token> post = infixToPostfix(tokenize(infix));
        LinkedStack<Node*> st;                             // build the tree from postfix with a stack
        try {
            for (const Token& t : post) {
                Node* n = new Node{t};
                if (t.kind == Token::Op) {
                    if (st.size() < 2) { delete n; throw std::invalid_argument("malformed formula: " + infix); }
                    n->right = st.pop(); n->left = st.pop();
                }
                st.push(n);
            }
            if (st.size() != 1) throw std::invalid_argument("malformed formula: " + infix);
        } catch (...) { while (!st.isEmpty()) destroy(st.pop()); throw; }
        root_ = st.pop();
        source_ = infix;
    }

    double evaluate(const Vars& v) const { return eval(root_, v); }
    double evaluate() const { Vars none; return eval(root_, none); }

    std::string toPrefix() const { std::string s; preorder(root_, s); return trim(s); }     // root, left, right
    std::string toPostfix() const { std::string s; postorder(root_, s); return trim(s); }   // left, right, root
    std::string toInfix() const { return infix(root_, true); }                               // left, root, right (inorder)

    int height() const { return height(root_); }
    int nodeCount() const { return count(root_, false); }
    int externalNodes() const { return count(root_, true); }              // leaves: numbers and variables
    int internalNodes() const { return nodeCount() - externalNodes(); }   // operators
    const std::string& source() const { return source_; }
    bool empty() const { return root_ == nullptr; }

private:
    Node* root_ = nullptr;
    std::string source_;
    static void destroy(Node* n) { if (!n) return; destroy(n->left); destroy(n->right); delete n; }
    static std::string trim(std::string s) { if (!s.empty() && s.back() == ' ') s.pop_back(); return s; }
    static std::string fmt(const Token& t) { return t.text; }
    static void preorder(const Node* n, std::string& s) { if (!n) return; s += fmt(n->tok) + " "; preorder(n->left, s); preorder(n->right, s); }
    static void postorder(const Node* n, std::string& s) { if (!n) return; postorder(n->left, s); postorder(n->right, s); s += fmt(n->tok) + " "; }
    static std::string infix(const Node* n, bool isRoot) {
        if (!n) return "";
        if (n->tok.kind != Token::Op) return fmt(n->tok);
        std::string s = infix(n->left, false) + " " + n->tok.text + " " + infix(n->right, false);
        return isRoot ? s : "(" + s + ")";
    }
    static int height(const Node* n) { return n ? 1 + std::max(height(n->left), height(n->right)) : -1; }
    static int count(const Node* n, bool leavesOnly) {
        if (!n) return 0;
        bool leaf = !n->left && !n->right;
        return (leavesOnly ? (leaf ? 1 : 0) : 1) + count(n->left, leavesOnly) + count(n->right, leavesOnly);
    }
    static double eval(const Node* n, const Vars& v) {                       // postorder evaluation
        if (!n) return 0;
        if (n->tok.kind == Token::Num) return n->tok.num;
        if (n->tok.kind == Token::Var) return v.get(n->tok.text);
        double a = eval(n->left, v), b = eval(n->right, v);
        switch (n->tok.text[0]) {
            case '+': return a + b;
            case '-': return a - b;
            case '*': return a * b;
            case '/': if (b == 0) throw std::domain_error("division by zero"); return a / b;
            default:  return std::pow(a, b);
        }
    }
};

}  // namespace dsa
