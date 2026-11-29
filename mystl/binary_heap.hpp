// mystl/binary_heap.hpp -- 自编完全二叉堆（优先级队列）
#pragma once
#include <cstddef>
#include <functional>
#include <stdexcept>
#include <utility>

#include "vector.hpp"

namespace mystl {

// Compare 返回 true 表示 a 的优先级低于 b（即 a 应排在后面）。
// 默认 std::less<T> 构成大顶堆；传 std::greater<T> 得小顶堆。
template <class T, class Compare = std::less<T>>
class binary_heap {
public:
    binary_heap() = default;
    explicit binary_heap(Compare cmp) : m_cmp(cmp) {}

    std::size_t size() const noexcept { return m_data.size(); }
    bool empty() const noexcept { return m_data.empty(); }

    const T& top() const {
        if (m_data.empty()) throw std::out_of_range("mystl::binary_heap::top");
        return m_data[0];
    }

    void push(const T& value) {
        m_data.push_back(value);
        sift_up(m_data.size() - 1);
    }

    void push(T&& value) {
        m_data.push_back(std::move(value));
        sift_up(m_data.size() - 1);
    }

    void pop() {
        if (m_data.empty()) return;
        m_data[0] = std::move(m_data.back());
        m_data.pop_back();
        if (!m_data.empty()) sift_down(0);
    }

    void pop(T& out) {
        if (m_data.empty()) throw std::out_of_range("mystl::binary_heap::pop");
        out = std::move(m_data[0]);
        pop();
    }

    void clear() { m_data.clear(); }

    // 堆中实际发生的比较次数，报告用
    std::size_t comparison_count() const noexcept { return m_compare_count; }
    void reset_counter() noexcept { m_compare_count = 0; }

    // 用已有序列原地建堆，O(n)
    void make_heap() {
        for (std::size_t i = m_data.size() / 2; i-- > 0;) sift_down(i);
    }

private:
    bool less_priority(const T& a, const T& b) {
        ++m_compare_count;
        return m_cmp(a, b);
    }

    void sift_up(std::size_t i) {
        while (i > 0) {
            std::size_t parent = (i - 1) / 2;
            if (!less_priority(m_data[parent], m_data[i])) break;
            std::swap(m_data[parent], m_data[i]);
            i = parent;
        }
    }

    void sift_down(std::size_t i) {
        std::size_t n = m_data.size();
        for (;;) {
            std::size_t l = i * 2 + 1;
            std::size_t r = l + 1;
            std::size_t best = i;
            if (l < n && less_priority(m_data[best], m_data[l])) best = l;
            if (r < n && less_priority(m_data[best], m_data[r])) best = r;
            if (best == i) break;
            std::swap(m_data[best], m_data[i]);
            i = best;
        }
    }

    vector<T> m_data;
    Compare m_cmp{};
    std::size_t m_compare_count = 0;
};

}  // namespace mystl
