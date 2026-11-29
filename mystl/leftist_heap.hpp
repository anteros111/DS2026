// mystl/leftist_heap.hpp -- 左式堆（可合并优先级队列，零路径长度 npl）
#pragma once
#include <cstddef>
#include <functional>

namespace mystl {

template <class T, class Compare = std::less<T>>
class leftist_heap {
    struct node {
        T value{};
        int npl = 0;  // null path length
        node* left = nullptr;
        node* right = nullptr;
    };

public:
    leftist_heap() = default;
    leftist_heap(const leftist_heap&) = delete;
    leftist_heap& operator=(const leftist_heap&) = delete;

    leftist_heap(leftist_heap&& other) noexcept : m_root(other.m_root), m_size(other.m_size) {
        other.m_root = nullptr;
        other.m_size = 0;
    }

    leftist_heap& operator=(leftist_heap&& other) noexcept {
        if (this != &other) {
            clear();
            m_root = other.m_root;
            m_size = other.m_size;
            other.m_root = nullptr;
            other.m_size = 0;
        }
        return *this;
    }

    ~leftist_heap() { clear(); }

    bool empty() const noexcept { return m_root == nullptr; }
    std::size_t size() const noexcept { return m_size; }

    const T& top() const { return m_root->value; }

    void push(const T& value) {
        leftist_heap single;
        single.m_root = new node{value, 0, nullptr, nullptr};
        single.m_size = 1;
        merge(single);
    }

    void pop() {
        if (!m_root) return;
        node* old = m_root;
        m_root = merge_nodes(m_root->left, m_root->right);
        delete old;
        --m_size;
    }

    // 合并另一堆（other 被清空）
    void merge(leftist_heap& other) {
        m_root = merge_nodes(m_root, other.m_root);
        m_size += other.m_size;
        other.m_root = nullptr;
        other.m_size = 0;
    }

    void clear() {
        destroy(m_root);
        m_root = nullptr;
        m_size = 0;
    }

private:
    static int npl_of(const node* n) { return n ? n->npl : 0; }

    node* merge_nodes(node* a, node* b) {
        if (!a) return b;
        if (!b) return a;
        // 保证 a 的根优先级不低于 b（Compare(a,b) 为真表示 a 优先级更低）
        if (m_cmp(a->value, b->value)) {
            node* t = a;
            a = b;
            b = t;
        }
        a->right = merge_nodes(a->right, b);
        // 左偏性质：左子 npl 不小于右子
        if (npl_of(a->left) < npl_of(a->right)) {
            node* t = a->left;
            a->left = a->right;
            a->right = t;
        }
        a->npl = npl_of(a->right) + 1;
        return a;
    }

    static void destroy(node* n) {
        if (!n) return;
        destroy(n->left);
        destroy(n->right);
        delete n;
    }

    node* m_root = nullptr;
    std::size_t m_size = 0;
    Compare m_cmp{};
};

}  // namespace mystl
