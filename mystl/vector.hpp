// mystl/vector.hpp -- 自编动态数组
#pragma once
#include <cstddef>
#include <initializer_list>
#include <stdexcept>
#include <utility>

namespace mystl {

template <class T>
class vector {
public:
    using value_type = T;
    using size_type = std::size_t;
    using iterator = T*;
    using const_iterator = const T*;

    vector() noexcept = default;

    explicit vector(size_type n) { resize(n); }

    vector(size_type n, const T& value) { assign(n, value); }

    vector(std::initializer_list<T> il) {
        reserve(il.size());
        for (const T& x : il) push_back(x);
    }

    vector(const vector& other) { assign(other.begin(), other.end()); }

    vector(vector&& other) noexcept {
        m_data = other.m_data;
        m_size = other.m_size;
        m_cap = other.m_cap;
        other.m_data = nullptr;
        other.m_size = 0;
        other.m_cap = 0;
    }

    vector& operator=(const vector& other) {
        if (this != &other) {
            vector tmp(other);
            swap(tmp);
        }
        return *this;
    }

    vector& operator=(vector&& other) noexcept {
        if (this != &other) {
            free_storage();
            m_data = other.m_data;
            m_size = other.m_size;
            m_cap = other.m_cap;
            other.m_data = nullptr;
            other.m_size = 0;
            other.m_cap = 0;
        }
        return *this;
    }

    ~vector() { free_storage(); }

    // 容量相关
    size_type size() const noexcept { return m_size; }
    size_type capacity() const noexcept { return m_cap; }
    bool empty() const noexcept { return m_size == 0; }
    T* data() noexcept { return m_data; }
    const T* data() const noexcept { return m_data; }

    // 元素访问
    T& operator[](size_type i) noexcept { return m_data[i]; }
    const T& operator[](size_type i) const noexcept { return m_data[i]; }

    T& at(size_type i) {
        if (i >= m_size) throw std::out_of_range("mystl::vector::at");
        return m_data[i];
    }
    const T& at(size_type i) const {
        if (i >= m_size) throw std::out_of_range("mystl::vector::at");
        return m_data[i];
    }

    T& front() noexcept { return m_data[0]; }
    const T& front() const noexcept { return m_data[0]; }
    T& back() noexcept { return m_data[m_size - 1]; }
    const T& back() const noexcept { return m_data[m_size - 1]; }

    iterator begin() noexcept { return m_data; }
    iterator end() noexcept { return m_data + m_size; }
    const_iterator begin() const noexcept { return m_data; }
    const_iterator end() const noexcept { return m_data + m_size; }

    // 容量调整
    void reserve(size_type n) {
        if (n <= m_cap) return;
        T* p = static_cast<T*>(::operator new(n * sizeof(T)));
        for (size_type i = 0; i < m_size; ++i) {
            new (p + i) T(std::move(m_data[i]));
            m_data[i].~T();
        }
        ::operator delete(m_data);
        m_data = p;
        m_cap = n;
    }

    void resize(size_type n) {
        if (n > m_size) {
            reserve(n);
            for (size_type i = m_size; i < n; ++i) new (m_data + i) T();
        } else {
            for (size_type i = n; i < m_size; ++i) m_data[i].~T();
        }
        m_size = n;
    }

    void resize(size_type n, const T& value) {
        if (n > m_size) {
            reserve(n);
            for (size_type i = m_size; i < n; ++i) new (m_data + i) T(value);
        } else if (n < m_size) {
            for (size_type i = n; i < m_size; ++i) m_data[i].~T();
        }
        m_size = n;
    }

    void shrink_to_fit() {
        if (m_size == m_cap) return;
        T* p = nullptr;
        if (m_size) {
            p = static_cast<T*>(::operator new(m_size * sizeof(T)));
            for (size_type i = 0; i < m_size; ++i) {
                new (p + i) T(std::move(m_data[i]));
                m_data[i].~T();
            }
        }
        ::operator delete(m_data);
        m_data = p;
        m_cap = m_size;
    }

    // 修改
    void push_back(const T& value) {
        ensure_grow();
        new (m_data + m_size) T(value);
        ++m_size;
    }

    void push_back(T&& value) {
        ensure_grow();
        new (m_data + m_size) T(std::move(value));
        ++m_size;
    }

    template <class... Args>
    T& emplace_back(Args&&... args) {
        ensure_grow();
        new (m_data + m_size) T(std::forward<Args>(args)...);
        return m_data[m_size++];
    }

    void pop_back() noexcept {
        if (m_size == 0) return;
        --m_size;
        m_data[m_size].~T();
    }

    void clear() noexcept {
        for (size_type i = 0; i < m_size; ++i) m_data[i].~T();
        m_size = 0;
    }

    void assign(size_type n, const T& value) {
        clear();
        reserve(n);
        for (size_type i = 0; i < n; ++i) new (m_data + i) T(value);
        m_size = n;
    }

    template <class InputIt>
    void assign(InputIt first, InputIt last) {
        clear();
        for (; first != last; ++first) push_back(*first);
    }

    // 在 pos 处插入，pos 为下标
    void insert(size_type pos, const T& value) {
        if (pos > m_size) throw std::out_of_range("mystl::vector::insert");
        ensure_grow();
        for (size_type i = m_size; i > pos; --i) {
            new (m_data + i) T(std::move(m_data[i - 1]));
            m_data[i - 1].~T();
        }
        new (m_data + pos) T(value);
        ++m_size;
    }

    // 删除下标 pos 处元素
    void erase(size_type pos) {
        if (pos >= m_size) throw std::out_of_range("mystl::vector::erase");
        for (size_type i = pos; i + 1 < m_size; ++i) m_data[i] = std::move(m_data[i + 1]);
        --m_size;
        m_data[m_size].~T();
    }

    void swap(vector& other) noexcept {
        std::swap(m_data, other.m_data);
        std::swap(m_size, other.m_size);
        std::swap(m_cap, other.m_cap);
    }

private:
    void ensure_grow() {
        if (m_size < m_cap) return;
        reserve(m_cap == 0 ? size_type(8) : m_cap * 2);
    }

    void free_storage() noexcept {
        clear();
        ::operator delete(m_data);
        m_data = nullptr;
        m_cap = 0;
    }

    T* m_data = nullptr;
    size_type m_size = 0;
    size_type m_cap = 0;
};

template <class T>
void swap(vector<T>& a, vector<T>& b) noexcept {
    a.swap(b);
}

}  // namespace mystl
