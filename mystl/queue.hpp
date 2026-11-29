// mystl/queue.hpp -- 自编循环队列（BFS 使用）
#pragma once
#include <cstddef>
#include <stdexcept>
#include <utility>

namespace mystl {

template <class T>
class queue {
public:
    queue() = default;
    queue(const queue&) = delete;
    queue& operator=(const queue&) = delete;
    queue(queue&& other) noexcept { swap(other); }
    queue& operator=(queue&& other) noexcept {
        if (this != &other) {
            release();
            swap(other);
        }
        return *this;
    }
    ~queue() { release(); }

    bool empty() const noexcept { return m_size == 0; }
    std::size_t size() const noexcept { return m_size; }
    std::size_t capacity() const noexcept { return m_cap; }

    T& front() { return m_data[m_head]; }
    const T& front() const { return m_data[m_head]; }
    T& back() { return m_data[(m_head + m_size - 1) % m_cap]; }
    const T& back() const { return m_data[(m_head + m_size - 1) % m_cap]; }

    void push(const T& value) {
        ensure_cap();
        m_data[idx(m_size)] = value;
        ++m_size;
    }

    void push(T&& value) {
        ensure_cap();
        m_data[idx(m_size)] = std::move(value);
        ++m_size;
    }

    void pop() {
        if (m_size == 0) return;
        m_head = (m_head + 1) % m_cap;
        --m_size;
        if (m_size == 0) m_head = 0;
    }

    void clear() {
        m_head = 0;
        m_size = 0;
    }

    void swap(queue& other) noexcept {
        std::swap(m_data, other.m_data);
        std::swap(m_cap, other.m_cap);
        std::swap(m_head, other.m_head);
        std::swap(m_size, other.m_size);
    }

private:
    std::size_t idx(std::size_t logical) const noexcept {
        return (m_head + logical) % m_cap;
    }

    void ensure_cap() {
        if (m_cap == 0 || m_size == m_cap) grow(m_cap == 0 ? std::size_t(8) : m_cap * 2);
    }

    void grow(std::size_t newcap) {
        T* p = new T[newcap];
        for (std::size_t i = 0; i < m_size; ++i) p[i] = std::move(m_data[idx(i)]);
        delete[] m_data;
        m_data = p;
        m_cap = newcap;
        m_head = 0;
    }

    void release() {
        delete[] m_data;
        m_data = nullptr;
        m_cap = 0;
        m_head = 0;
        m_size = 0;
    }

    T* m_data = nullptr;
    std::size_t m_cap = 0;
    std::size_t m_head = 0;
    std::size_t m_size = 0;
};

}  // namespace mystl
