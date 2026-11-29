// mystl/splay_tree.hpp -- 伸展树（伸展操作把访问结点旋到根）
#pragma once
#include <cstddef>
#include <functional>

namespace mystl {

template <class Key, class Compare = std::less<Key>>
class splay_tree {
    struct node {
        Key key;
        node* left = nullptr;
        node* right = nullptr;
        node* parent = nullptr;
    };

public:
    splay_tree() = default;
    splay_tree(const splay_tree&) = delete;
    splay_tree& operator=(const splay_tree&) = delete;
    ~splay_tree() { clear(); }

    std::size_t size() const noexcept { return m_size; }
    bool empty() const noexcept { return m_size == 0; }

    bool insert(const Key& key) {
        // 普通 BST 插入
        node* parent = nullptr;
        node* cur = m_root;
        while (cur) {
            parent = cur;
            if (m_cmp(key, cur->key))
                cur = cur->left;
            else if (m_cmp(cur->key, key))
                cur = cur->right;
            else {
                splay(cur);  // 已存在：伸展到根
                return false;
            }
        }
        node* n = new node{key};
        n->parent = parent;
        if (!parent)
            m_root = n;
        else if (m_cmp(key, parent->key))
            parent->left = n;
        else
            parent->right = n;
        ++m_size;
        splay(n);
        return true;
    }

    bool contains(const Key& key) {
        node* n = find_node(key);
        if (!n) return false;
        splay(n);
        return true;
    }

    bool erase(const Key& key) {
        node* n = find_node(key);
        if (!n) return false;
        splay(n);
        node* l = n->left;
        node* r = n->right;
        if (l) l->parent = nullptr;
        if (r) r->parent = nullptr;
        delete n;
        --m_size;

        if (!l) {
            m_root = r;
        } else if (!r) {
            m_root = l;
        } else {
            // 取左子树最大结点为新根
            m_root = l;
            node* m = l;
            while (m->right) m = m->right;
            splay(m);
            m->right = r;
            r->parent = m;
        }
        return true;
    }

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

    void rotate_left(node* x) {
        node* y = x->right;
        x->right = y->left;
        if (y->left) y->left->parent = x;
        y->parent = x->parent;
        if (!x->parent)
            m_root = y;
        else if (x == x->parent->left)
            x->parent->left = y;
        else
            x->parent->right = y;
        y->left = x;
        x->parent = y;
    }

    void rotate_right(node* x) {
        node* y = x->left;
        x->left = y->right;
        if (y->right) y->right->parent = x;
        y->parent = x->parent;
        if (!x->parent)
            m_root = y;
        else if (x == x->parent->right)
            x->parent->right = y;
        else
            x->parent->left = y;
        y->right = x;
        x->parent = y;
    }

    // 自底向上伸展：zig / zig-zig / zig-zag
    void splay(node* x) {
        while (x->parent) {
            node* p = x->parent;
            node* g = p->parent;
            if (!g) {
                if (x == p->left)
                    rotate_right(p);
                else
                    rotate_left(p);
            } else if (x == p->left && p == g->left) {
                rotate_right(g);
                rotate_right(p);
            } else if (x == p->right && p == g->right) {
                rotate_left(g);
                rotate_left(p);
            } else if (x == p->right && p == g->left) {
                rotate_left(p);
                rotate_right(g);
            } else {
                rotate_right(p);
                rotate_left(g);
            }
        }
    }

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
