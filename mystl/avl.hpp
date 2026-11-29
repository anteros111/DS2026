// mystl/avl.hpp -- AVL 平衡二叉搜索树（含 LL/RR/LR/RL 旋转）
#pragma once
#include <cstddef>
#include <functional>

namespace mystl {

template <class Key, class Compare = std::less<Key>>
class avl_tree {
    struct node {
        Key key;
        node* left = nullptr;
        node* right = nullptr;
        int height = 1;
    };

public:
    avl_tree() = default;
    avl_tree(const avl_tree&) = delete;
    avl_tree& operator=(const avl_tree&) = delete;
    ~avl_tree() { clear(); }

    std::size_t size() const noexcept { return m_size; }
    bool empty() const noexcept { return m_size == 0; }
    std::size_t height() const noexcept { return h(m_root); }

    bool insert(const Key& key) {
        bool inserted = false;
        m_root = insert_impl(m_root, key, inserted);
        if (inserted) ++m_size;
        return inserted;
    }

    bool contains(const Key& key) const {
        const node* cur = m_root;
        while (cur) {
            if (m_cmp(key, cur->key))
                cur = cur->left;
            else if (m_cmp(cur->key, key))
                cur = cur->right;
            else
                return true;
        }
        return false;
    }

    bool erase(const Key& key) {
        bool removed = false;
        m_root = erase_impl(m_root, key, removed);
        if (removed) --m_size;
        return removed;
    }

    template <class Fn>
    void inorder(Fn fn) const {
        walk(m_root, fn);
    }

    void clear() {
        destroy(m_root);
        m_root = nullptr;
        m_size = 0;
    }

private:
    static int h(const node* n) { return n ? n->height : 0; }

    static void update(node* n) {
        int a = h(n->left), b = h(n->right);
        n->height = 1 + (a > b ? a : b);
    }

    static int balance(const node* n) { return n ? h(n->left) - h(n->right) : 0; }

    static node* rotate_right(node* y) {
        node* x = y->left;
        y->left = x->right;
        x->right = y;
        update(y);
        update(x);
        return x;
    }

    static node* rotate_left(node* x) {
        node* y = x->right;
        x->right = y->left;
        y->left = x;
        update(x);
        update(y);
        return y;
    }

    static node* rebalance(node* n) {
        update(n);
        int bf = balance(n);
        if (bf > 1) {
            if (balance(n->left) < 0) n->left = rotate_left(n->left);  // LR
            return rotate_right(n);                                    // LL
        }
        if (bf < -1) {
            if (balance(n->right) > 0) n->right = rotate_right(n->right);  // RL
            return rotate_left(n);                                         // RR
        }
        return n;
    }

    node* insert_impl(node* n, const Key& key, bool& inserted) {
        if (!n) {
            inserted = true;
            return new node{key};
        }
        if (m_cmp(key, n->key))
            n->left = insert_impl(n->left, key, inserted);
        else if (m_cmp(n->key, key))
            n->right = insert_impl(n->right, key, inserted);
        else
            return n;  // 重复键
        return rebalance(n);
    }

    static node* min_node(node* n) {
        while (n->left) n = n->left;
        return n;
    }

    node* erase_impl(node* n, const Key& key, bool& removed) {
        if (!n) return nullptr;
        if (m_cmp(key, n->key)) {
            n->left = erase_impl(n->left, key, removed);
        } else if (m_cmp(n->key, key)) {
            n->right = erase_impl(n->right, key, removed);
        } else {
            removed = true;
            if (!n->left || !n->right) {
                node* child = n->left ? n->left : n->right;
                delete n;
                return child;
            }
            node* succ = min_node(n->right);
            n->key = succ->key;
            bool ignored = false;
            n->right = erase_impl(n->right, succ->key, ignored);
        }
        return rebalance(n);
    }

    template <class Fn>
    static void walk(const node* n, Fn& fn) {
        if (!n) return;
        walk(n->left, fn);
        fn(n->key);
        walk(n->right, fn);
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
