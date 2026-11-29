// mystl/red_black_tree.hpp -- 红黑树（CLRS 插入与删除）
#pragma once
#include <cstddef>
#include <functional>

namespace mystl {

template <class Key, class Compare = std::less<Key>>
class red_black_tree {
    enum Color { RED, BLACK };

    struct node {
        Key key{};
        Color color = BLACK;
        node* left = nullptr;
        node* right = nullptr;
        node* parent = nullptr;
    };

public:
    red_black_tree() {
        m_nil = new node{};
        m_nil->color = BLACK;
        m_nil->left = m_nil->right = m_nil->parent = m_nil;
        m_root = m_nil;
    }

    red_black_tree(const red_black_tree&) = delete;
    red_black_tree& operator=(const red_black_tree&) = delete;

    ~red_black_tree() {
        destroy(m_root);
        delete m_nil;
    }

    std::size_t size() const noexcept { return m_size; }
    bool empty() const noexcept { return m_size == 0; }

    bool insert(const Key& key) {
        node* y = m_nil;
        node* x = m_root;
        while (x != m_nil) {
            y = x;
            if (m_cmp(key, x->key))
                x = x->left;
            else if (m_cmp(x->key, key))
                x = x->right;
            else
                return false;  // 已存在
        }
        node* z = new node{key, RED, m_nil, m_nil, y};
        if (y == m_nil)
            m_root = z;
        else if (m_cmp(key, y->key))
            y->left = z;
        else
            y->right = z;
        ++m_size;
        insert_fixup(z);
        return true;
    }

    bool contains(const Key& key) const { return find_node(key) != m_nil; }

    bool erase(const Key& key) {
        node* z = find_node(key);
        if (z == m_nil) return false;
        erase_node(z);
        --m_size;
        return true;
    }

    template <class Fn>
    void inorder(Fn fn) const {
        walk(m_root, fn);
    }

    std::size_t height() const { return height_of(m_root); }

    // 自检：根为黑、红结点无红孩子、黑高一致
    bool validate() const {
        if (m_root == m_nil) return true;
        if (m_root->color != BLACK) return false;
        int bh = -1;
        return validate_impl(m_root, 0, bh);
    }

private:
    node* find_node(const Key& key) const {
        node* cur = m_root;
        while (cur != m_nil) {
            if (m_cmp(key, cur->key))
                cur = cur->left;
            else if (m_cmp(cur->key, key))
                cur = cur->right;
            else
                return cur;
        }
        return m_nil;
    }

    void rotate_left(node* x) {
        node* y = x->right;
        x->right = y->left;
        if (y->left != m_nil) y->left->parent = x;
        y->parent = x->parent;
        if (x->parent == m_nil)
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
        if (y->right != m_nil) y->right->parent = x;
        y->parent = x->parent;
        if (x->parent == m_nil)
            m_root = y;
        else if (x == x->parent->right)
            x->parent->right = y;
        else
            x->parent->left = y;
        y->right = x;
        x->parent = y;
    }

    void insert_fixup(node* z) {
        while (z->parent->color == RED) {
            if (z->parent == z->parent->parent->left) {
                node* y = z->parent->parent->right;
                if (y->color == RED) {
                    z->parent->color = BLACK;
                    y->color = BLACK;
                    z->parent->parent->color = RED;
                    z = z->parent->parent;
                } else {
                    if (z == z->parent->right) {
                        z = z->parent;
                        rotate_left(z);
                    }
                    z->parent->color = BLACK;
                    z->parent->parent->color = RED;
                    rotate_right(z->parent->parent);
                }
            } else {
                node* y = z->parent->parent->left;
                if (y->color == RED) {
                    z->parent->color = BLACK;
                    y->color = BLACK;
                    z->parent->parent->color = RED;
                    z = z->parent->parent;
                } else {
                    if (z == z->parent->left) {
                        z = z->parent;
                        rotate_right(z);
                    }
                    z->parent->color = BLACK;
                    z->parent->parent->color = RED;
                    rotate_left(z->parent->parent);
                }
            }
        }
        m_root->color = BLACK;
    }

    void transplant(node* u, node* v) {
        if (u->parent == m_nil)
            m_root = v;
        else if (u == u->parent->left)
            u->parent->left = v;
        else
            u->parent->right = v;
        v->parent = u->parent;
    }

    node* minimum(node* x) const {
        while (x->left != m_nil) x = x->left;
        return x;
    }

    void erase_node(node* z) {
        node* y = z;
        node* x = m_nil;
        Color y_original = y->color;
        if (z->left == m_nil) {
            x = z->right;
            transplant(z, z->right);
        } else if (z->right == m_nil) {
            x = z->left;
            transplant(z, z->left);
        } else {
            y = minimum(z->right);
            y_original = y->color;
            x = y->right;
            if (y->parent == z) {
                x->parent = y;
            } else {
                transplant(y, y->right);
                y->right = z->right;
                y->right->parent = y;
            }
            transplant(z, y);
            y->left = z->left;
            y->left->parent = y;
            y->color = z->color;
        }
        delete z;
        if (y_original == BLACK) delete_fixup(x);
    }

    void delete_fixup(node* x) {
        while (x != m_root && x->color == BLACK) {
            if (x == x->parent->left) {
                node* w = x->parent->right;
                if (w->color == RED) {
                    w->color = BLACK;
                    x->parent->color = RED;
                    rotate_left(x->parent);
                    w = x->parent->right;
                }
                if (w->left->color == BLACK && w->right->color == BLACK) {
                    w->color = RED;
                    x = x->parent;
                } else {
                    if (w->right->color == BLACK) {
                        w->left->color = BLACK;
                        w->color = RED;
                        rotate_right(w);
                        w = x->parent->right;
                    }
                    w->color = x->parent->color;
                    x->parent->color = BLACK;
                    w->right->color = BLACK;
                    rotate_left(x->parent);
                    x = m_root;
                }
            } else {
                node* w = x->parent->left;
                if (w->color == RED) {
                    w->color = BLACK;
                    x->parent->color = RED;
                    rotate_right(x->parent);
                    w = x->parent->left;
                }
                if (w->right->color == BLACK && w->left->color == BLACK) {
                    w->color = RED;
                    x = x->parent;
                } else {
                    if (w->left->color == BLACK) {
                        w->right->color = BLACK;
                        w->color = RED;
                        rotate_left(w);
                        w = x->parent->left;
                    }
                    w->color = x->parent->color;
                    x->parent->color = BLACK;
                    w->left->color = BLACK;
                    rotate_right(x->parent);
                    x = m_root;
                }
            }
        }
        x->color = BLACK;
    }

    bool validate_impl(const node* n, int blacks, int& expected) const {
        if (n == m_nil) {
            if (expected < 0) {
                expected = blacks;
                return true;
            }
            return blacks == expected;
        }
        if (n->color == RED) {
            if (n->left->color == RED || n->right->color == RED) return false;
        }
        int add = (n->color == BLACK) ? 1 : 0;
        return validate_impl(n->left, blacks + add, expected) &&
               validate_impl(n->right, blacks + add, expected);
    }

    template <class Fn>
    static void walk(const node* n, Fn& fn) {
        if (!n) return;
        walk(n->left, fn);
        fn(n->key);
        walk(n->right, fn);
    }

    std::size_t height_of(const node* n) const {
        if (n == nullptr || n == m_nil) return 0;
        std::size_t a = height_of(n->left), b = height_of(n->right);
        return 1 + (a > b ? a : b);
    }

    void destroy(node* n) {
        if (n == nullptr || n == m_nil) return;
        destroy(n->left);
        destroy(n->right);
        delete n;
    }

    node* m_nil = nullptr;
    node* m_root = nullptr;
    std::size_t m_size = 0;
    Compare m_cmp{};
};

}  // namespace mystl
