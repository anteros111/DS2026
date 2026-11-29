// mystl/list.hpp -- 自编双向链表
#pragma once
#include <cstddef>
#include <utility>

namespace mystl {

template <class T>
class list {
    struct node {
        T value;
        node* prev;
        node* next;
    };

public:
    struct iterator {
        node* p = nullptr;

        T& operator*() const { return p->value; }
        T* operator->() const { return &p->value; }
        iterator& operator++() {
            p = p->next;
            return *this;
        }
        iterator operator++(int) {
            iterator t = *this;
            p = p->next;
            return t;
        }
        iterator& operator--() {
            p = p->prev;
            return *this;
        }
        bool operator==(const iterator& o) const { return p == o.p; }
        bool operator!=(const iterator& o) const { return p != o.p; }
    };

    struct const_iterator {
        const node* p = nullptr;

        const T& operator*() const { return p->value; }
        const T* operator->() const { return &p->value; }
        const_iterator& operator++() {
            p = p->next;
            return *this;
        }
        bool operator==(const const_iterator& o) const { return p == o.p; }
        bool operator!=(const const_iterator& o) const { return p != o.p; }
    };

    list() { init_sentinel(); }

    list(const list& other) {
        init_sentinel();
        for (const T& v : other) push_back(v);
    }

    list& operator=(const list& other) {
        if (this != &other) {
            list tmp(other);
            swap(tmp);
        }
        return *this;
    }

    list(list&& other) noexcept {
        init_sentinel();
        swap(other);
    }

    list& operator=(list&& other) noexcept {
        if (this != &other) {
            clear();
            swap(other);
        }
        return *this;
    }

    ~list() {
        clear();
        delete m_head;
    }

    std::size_t size() const noexcept { return m_size; }
    bool empty() const noexcept { return m_size == 0; }

    T& front() { return m_head->next->value; }
    const T& front() const { return m_head->next->value; }
    T& back() { return m_head->prev->value; }
    const T& back() const { return m_head->prev->value; }

    iterator begin() { return iterator{m_head->next}; }
    iterator end() { return iterator{m_head}; }
    const_iterator begin() const { return const_iterator{m_head->next}; }
    const_iterator end() const { return const_iterator{m_head}; }

    void push_back(const T& value) { link_before(m_head, value, nullptr); }
    void push_front(const T& value) { link_before(m_head->next, value, nullptr); }

    void pop_front() {
        if (m_size) unlink(m_head->next);
    }
    void pop_back() {
        if (m_size) unlink(m_head->prev);
    }

    // 在 pos 前插入，返回新元素迭代器
    iterator insert(iterator pos, const T& value) {
        node* n = link_before(pos.p, value, nullptr);
        return iterator{n};
    }

    // 删除 pos 指向的元素，返回下一个元素迭代器
    iterator erase(iterator pos) {
        node* next = pos.p->next;
        unlink(pos.p);
        return iterator{next};
    }

    void clear() {
        node* cur = m_head->next;
        while (cur != m_head) {
            node* nxt = cur->next;
            delete cur;
            cur = nxt;
        }
        m_head->next = m_head;
        m_head->prev = m_head;
        m_size = 0;
    }

    void swap(list& other) noexcept {
        std::swap(m_head, other.m_head);
        std::swap(m_size, other.m_size);
    }

private:
    void init_sentinel() {
        m_head = new node{T(), nullptr, nullptr};
        m_head->next = m_head;
        m_head->prev = m_head;
    }

    node* link_before(node* pos, const T& value, node*) {
        node* n = new node{value, pos->prev, pos};
        pos->prev->next = n;
        pos->prev = n;
        ++m_size;
        return n;
    }

    void unlink(node* n) {
        n->prev->next = n->next;
        n->next->prev = n->prev;
        delete n;
        --m_size;
    }

    node* m_head = nullptr;
    std::size_t m_size = 0;
};

}  // namespace mystl
