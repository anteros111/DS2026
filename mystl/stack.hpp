// mystl/stack.hpp -- 自编栈（基于自编 vector 的适配器）
#pragma once
#include "vector.hpp"

namespace mystl {

template <class T, class Container = vector<T>>
class stack {
public:
    stack() = default;

    bool empty() const noexcept { return m_c.empty(); }
    std::size_t size() const noexcept { return m_c.size(); }

    T& top() { return m_c.back(); }
    const T& top() const { return m_c.back(); }

    void push(const T& value) { m_c.push_back(value); }
    void push(T&& value) { m_c.push_back(static_cast<T&&>(value)); }

    void pop() { m_c.pop_back(); }

    void clear() { m_c.clear(); }

    // 便于实验中打印栈内状态：自底向上
    const Container& container() const noexcept { return m_c; }

private:
    Container m_c;
};

}  // namespace mystl
