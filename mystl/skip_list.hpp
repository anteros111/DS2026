// mystl/skip_list.hpp -- 跳表（概率平衡的有序字典）
#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>

namespace mystl {

template <class Key, class Compare = std::less<Key>>
class skip_list {
    static constexpr int MAX_LEVEL = 16;

    struct node {
        Key key{};
        node* forward[MAX_LEVEL]{};
    };

public:
    skip_list() {
        m_head = new node();
        m_level = 1;
        for (int i = 0; i < MAX_LEVEL; ++i) m_head->forward[i] = nullptr;
    }

    skip_list(const skip_list&) = delete;
    skip_list& operator=(const skip_list&) = delete;

    ~skip_list() {
        node* cur = m_head;
        while (cur) {
            node* nxt = cur->forward[0];
            delete cur;
            cur = nxt;
        }
    }

    std::size_t size() const noexcept { return m_size; }
    bool empty() const noexcept { return m_size == 0; }
    int level() const noexcept { return m_level; }

    bool contains(const Key& key) const {
        const node* cur = m_head;
        for (int i = m_level - 1; i >= 0; --i) {
            while (cur->forward[i] && m_cmp(cur->forward[i]->key, key)) cur = cur->forward[i];
        }
        cur = cur->forward[0];
        return cur && !m_cmp(key, cur->key) && !m_cmp(cur->key, key);
    }

    bool insert(const Key& key) {
        node* update[MAX_LEVEL];
        node* cur = m_head;
        for (int i = m_level - 1; i >= 0; --i) {
            while (cur->forward[i] && m_cmp(cur->forward[i]->key, key)) cur = cur->forward[i];
            update[i] = cur;
        }
        node* next = cur->forward[0];
        if (next && !m_cmp(key, next->key) && !m_cmp(next->key, key)) return false;

        int lvl = random_level();
        if (lvl > m_level) {
            for (int i = m_level; i < lvl; ++i) update[i] = m_head;
            m_level = lvl;
        }
        node* n = new node();
        n->key = key;
        for (int i = 0; i < lvl; ++i) {
            n->forward[i] = update[i]->forward[i];
            update[i]->forward[i] = n;
        }
        ++m_size;
        return true;
    }

    bool erase(const Key& key) {
        node* update[MAX_LEVEL];
        node* cur = m_head;
        for (int i = m_level - 1; i >= 0; --i) {
            while (cur->forward[i] && m_cmp(cur->forward[i]->key, key)) cur = cur->forward[i];
            update[i] = cur;
        }
        node* target = cur->forward[0];
        if (!target || m_cmp(key, target->key) || m_cmp(target->key, key)) return false;

        for (int i = 0; i < m_level; ++i) {
            if (update[i]->forward[i] != target) continue;
            update[i]->forward[i] = target->forward[i];
        }
        delete target;
        --m_size;
        while (m_level > 1 && m_head->forward[m_level - 1] == nullptr) --m_level;
        return true;
    }

    // 按层序遍历所有关键字（升序）
    template <class Fn>
    void for_each(Fn fn) const {
        for (const node* cur = m_head->forward[0]; cur; cur = cur->forward[0]) fn(cur->key);
    }

    // 与其它有序容器同名接口，便于统一测试
    template <class Fn>
    void inorder(Fn fn) const {
        for_each(fn);
    }

private:
    int random_level() {
        // 自实现线性同余，每层 1/2 概率上升，避免依赖 rand()
        int lvl = 1;
        while (lvl < MAX_LEVEL && (next_random() & 1)) ++lvl;
        return lvl;
    }

    std::uint32_t next_random() {
        m_seed = m_seed * 1664525u + 1013904223u;
        return m_seed >> 16;
    }

    node* m_head = nullptr;
    int m_level = 1;
    std::size_t m_size = 0;
    std::uint32_t m_seed = 20260101u;
    Compare m_cmp{};
};

}  // namespace mystl
