// mystl/binary_tree.hpp -- 自编二叉树，Huffman 建树使用
#pragma once
#include <cstddef>
#include <stdexcept>

namespace mystl {

template <class T>
class binary_tree {
public:
    struct node {
        T value;
        node* left;
        node* right;
    };

    binary_tree() noexcept = default;

    explicit binary_tree(const T& value) { m_root = new node{value, nullptr, nullptr}; }

    binary_tree(const binary_tree&) = delete;
    binary_tree& operator=(const binary_tree&) = delete;

    binary_tree(binary_tree&& other) noexcept : m_root(other.m_root) { other.m_root = nullptr; }

    binary_tree& operator=(binary_tree&& other) noexcept {
        if (this != &other) {
            clear();
            m_root = other.m_root;
            other.m_root = nullptr;
        }
        return *this;
    }

    ~binary_tree() { clear(); }

    node* root() noexcept { return m_root; }
    const node* root() const noexcept { return m_root; }
    bool empty() const noexcept { return m_root == nullptr; }

    void clear() {
        destroy(m_root);
        m_root = nullptr;
    }

    // 以 value 为根，接上左右子树（接管所有权）
    static binary_tree join(const T& value, binary_tree&& lhs, binary_tree&& rhs) {
        binary_tree t;
        t.m_root = new node{value, lhs.m_root, rhs.m_root};
        lhs.m_root = nullptr;
        rhs.m_root = nullptr;
        return t;
    }

    // 中序遍历，回调 (node*, depth)
    template <class Fn>
    void inorder(Fn fn) const {
        inorder_impl(m_root, 0, fn);
    }

    // 先序遍历，回调 (node*, depth)
    template <class Fn>
    void preorder(Fn fn) const {
        preorder_impl(m_root, 0, fn);
    }

    std::size_t node_count() const { return count_impl(m_root); }

    std::size_t height() const { return height_impl(m_root); }

    template <class Fn>
    void for_each_leaf(Fn fn) const {
        leaf_impl(m_root, 0, fn);
    }

private:
    static void destroy(node* n) {
        if (!n) return;
        destroy(n->left);
        destroy(n->right);
        delete n;
    }

    template <class Fn>
    static void inorder_impl(const node* n, std::size_t depth, Fn& fn) {
        if (!n) return;
        inorder_impl(n->left, depth + 1, fn);
        fn(n, depth);
        inorder_impl(n->right, depth + 1, fn);
    }

    template <class Fn>
    static void preorder_impl(const node* n, std::size_t depth, Fn& fn) {
        if (!n) return;
        fn(n, depth);
        preorder_impl(n->left, depth + 1, fn);
        preorder_impl(n->right, depth + 1, fn);
    }

    template <class Fn>
    static void leaf_impl(const node* n, std::size_t depth, Fn& fn) {
        if (!n) return;
        if (!n->left && !n->right) fn(n, depth);
        leaf_impl(n->left, depth + 1, fn);
        leaf_impl(n->right, depth + 1, fn);
    }

    static std::size_t count_impl(const node* n) {
        if (!n) return 0;
        return 1 + count_impl(n->left) + count_impl(n->right);
    }

    static std::size_t height_impl(const node* n) {
        if (!n) return 0;
        std::size_t a = height_impl(n->left);
        std::size_t b = height_impl(n->right);
        return 1 + (a > b ? a : b);
    }

    node* m_root = nullptr;
};

}  // namespace mystl
