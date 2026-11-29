// mystl/bst.hpp -- 二叉搜索树（不平衡，作为与其他搜索树对照的基线）
#pragma once
#include <cstddef>
#include <functional>

namespace mystl {

template <class Key, class Compare = std::less<Key>>
class bst {
    struct node {
        Key key;
        node* left = nullptr;
        node* right = nullptr;
    };

public:
    bst() = default;
    bst(const bst&) = delete;
    bst& operator=(const bst&) = delete;
    ~bst() { clear(); }

    std::size_t size() const noexcept { return m_size; }
    bool empty() const noexcept { return m_size == 0; }

    bool insert(const Key& key) {
        node** cur = &m_root;
        while (*cur) {
            if (m_cmp(key, (*cur)->key))
                cur = &(*cur)->left;
            else if (m_cmp((*cur)->key, key))
                cur = &(*cur)->right;
            else
                return false;  // 已存在
        }
        *cur = new node{key};
        ++m_size;
        return true;
    }

    node* find_node(const Key& key) const {
        node* cur = m_root;
        while (cur) {
            if (m_cmp(key, cur->key))
                cur = cur->left;
            else if (m_cmp(cur->key, key))
                cur = cur->right;
            else
                return cur;
        }
        return nullptr;
    }

    bool contains(const Key& key) const { return find_node(key) != nullptr; }

    bool erase(const Key& key) {
        node** cur = &m_root;
        while (*cur) {
            if (m_cmp(key, (*cur)->key))
                cur = &(*cur)->left;
            else if (m_cmp((*cur)->key, key))
                cur = &(*cur)->right;
            else
                break;
        }
        if (!*cur) return false;
        node* target = *cur;
        if (!target->left) {
            *cur = target->right;
        } else if (!target->right) {
            *cur = target->left;
        } else {
            // 用右子树最小结点替换
            node** succ = &target->right;
            while ((*succ)->left) succ = &(*succ)->left;
            node* s = *succ;
            *succ = s->right;
            s->left = target->left;
            s->right = target->right;
            *cur = s;
        }
        delete target;
        --m_size;
        return true;
    }

    // 中序遍历
    template <class Fn>
    void inorder(Fn fn) const {
        walk(m_root, fn);
    }

    std::size_t height() const { return height_of(m_root); }

    void clear() {
        destroy(m_root);
        m_root = nullptr;
        m_size = 0;
    }

private:
    template <class Fn>
    static void walk(const node* n, Fn& fn) {
        if (!n) return;
        walk(n->left, fn);
        fn(n->key);
        walk(n->right, fn);
    }

    static std::size_t height_of(const node* n) {
        if (!n) return 0;
        std::size_t a = height_of(n->left), b = height_of(n->right);
        return 1 + (a > b ? a : b);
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
