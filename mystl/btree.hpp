// mystl/btree.hpp -- B 树（最小度数 T，结点最多 2T-1 个关键字）
#pragma once
#include <cstddef>
#include <functional>

namespace mystl {

template <class Key, int T = 3, class Compare = std::less<Key>>
class btree {
    static_assert(T >= 2, "B 树最小度数至少为 2");
    static constexpr int MAX_KEYS = 2 * T - 1;
    static constexpr int MAX_CHILDREN = 2 * T;

    struct node {
        int n = 0;                       // 当前关键字个数
        bool leaf = true;
        Key keys[MAX_KEYS];              // 关键字
        node* children[MAX_CHILDREN]{};  // 子结点
    };

public:
    btree() = default;
    btree(const btree&) = delete;
    btree& operator=(const btree&) = delete;
    ~btree() { clear(); }

    std::size_t size() const noexcept { return m_size; }
    bool empty() const noexcept { return m_size == 0; }
    std::size_t height() const { return height_of(m_root); }

    bool contains(const Key& key) const { return find_impl(m_root, key) != nullptr; }

    bool insert(const Key& key) {
        if (!m_root) {
            m_root = new node();
            m_root->leaf = true;
            m_root->n = 1;
            m_root->keys[0] = key;
            m_size = 1;
            return true;
        }
        // 已存在则不插入
        if (find_impl(m_root, key)) return false;

        if (m_root->n == MAX_KEYS) {
            node* s = new node();
            s->leaf = false;
            s->children[0] = m_root;
            split_child(s, 0);
            m_root = s;
        }
        insert_nonfull(m_root, key);
        ++m_size;
        return true;
    }

    template <class Fn>
    void inorder(Fn fn) const {
        walk(m_root, fn);
    }

    // 自检：关键字有序、子结点数与关键字数匹配、深度一致
    bool validate() const {
        int leaf_depth = -1;
        return validate_impl(m_root, 0, leaf_depth);
    }

    void clear() {
        destroy(m_root);
        m_root = nullptr;
        m_size = 0;
    }

private:
    const node* find_impl(const node* n, const Key& key) const {
        while (n) {
            int i = 0;
            while (i < n->n && m_cmp(n->keys[i], key)) ++i;
            if (i < n->n && !m_cmp(key, n->keys[i])) return n;
            if (n->leaf) return nullptr;
            n = n->children[i];
        }
        return nullptr;
    }

    void split_child(node* parent, int idx) {
        node* full = parent->children[idx];
        node* right = new node();
        right->leaf = full->leaf;
        right->n = T - 1;

        for (int j = 0; j < T - 1; ++j) right->keys[j] = full->keys[j + T];
        if (!full->leaf) {
            for (int j = 0; j < T; ++j) right->children[j] = full->children[j + T];
        }
        full->n = T - 1;

        for (int j = parent->n; j >= idx + 1; --j) parent->children[j + 1] = parent->children[j];
        parent->children[idx + 1] = right;

        for (int j = parent->n - 1; j >= idx; --j) parent->keys[j + 1] = parent->keys[j];
        parent->keys[idx] = full->keys[T - 1];
        ++parent->n;
    }

    void insert_nonfull(node* n, const Key& key) {
        int i = n->n - 1;
        if (n->leaf) {
            while (i >= 0 && m_cmp(key, n->keys[i])) {
                n->keys[i + 1] = n->keys[i];
                --i;
            }
            n->keys[i + 1] = key;
            ++n->n;
            return;
        }
        while (i >= 0 && m_cmp(key, n->keys[i])) --i;
        ++i;
        if (n->children[i]->n == MAX_KEYS) {
            split_child(n, i);
            if (m_cmp(n->keys[i], key)) ++i;
        }
        insert_nonfull(n->children[i], key);
    }

    template <class Fn>
    static void walk(const node* n, Fn& fn) {
        if (!n) return;
        for (int i = 0; i < n->n; ++i) {
            if (!n->leaf) walk(n->children[i], fn);
            fn(n->keys[i]);
        }
        if (!n->leaf) walk(n->children[n->n], fn);
    }

    bool validate_impl(const node* n, int depth, int& leaf_depth) const {
        if (!n) return true;
        if (n->n < 1 || n->n > MAX_KEYS) return false;
        for (int i = 1; i < n->n; ++i) {
            if (!m_cmp(n->keys[i - 1], n->keys[i])) return false;
        }
        if (n->leaf) {
            if (leaf_depth < 0)
                leaf_depth = depth;
            else if (leaf_depth != depth)
                return false;
            return true;
        }
        for (int i = 0; i <= n->n; ++i) {
            if (!n->children[i]) return false;
            // 子结点 i 的关键字区间：大于 keys[i-1]，小于 keys[i]
            if (i > 0 && !all_greater(n->children[i], n->keys[i - 1])) return false;
            if (i < n->n && !all_less(n->children[i], n->keys[i])) return false;
            if (!validate_impl(n->children[i], depth + 1, leaf_depth)) return false;
        }
        return true;
    }

    bool all_less(const node* n, const Key& bound) const {
        if (!n) return true;
        for (int i = 0; i < n->n; ++i) {
            if (!m_cmp(n->keys[i], bound)) return false;
        }
        for (int i = 0; i <= n->n; ++i) {
            if (!n->leaf && !all_less(n->children[i], bound)) return false;
        }
        return true;
    }

    bool all_greater(const node* n, const Key& bound) const {
        if (!n) return true;
        for (int i = 0; i < n->n; ++i) {
            if (!m_cmp(bound, n->keys[i])) return false;
        }
        for (int i = 0; i <= n->n; ++i) {
            if (!n->leaf && !all_greater(n->children[i], bound)) return false;
        }
        return true;
    }

    std::size_t height_of(const node* n) const {
        if (!n) return 0;
        std::size_t h = 1;
        const node* cur = n;
        while (!cur->leaf) {
            cur = cur->children[0];
            ++h;
        }
        return h;
    }

    void destroy(node* n) {
        if (!n) return;
        if (!n->leaf) {
            for (int i = 0; i <= n->n; ++i) destroy(n->children[i]);
        }
        delete n;
    }

    node* m_root = nullptr;
    std::size_t m_size = 0;
    Compare m_cmp{};
};

}  // namespace mystl
