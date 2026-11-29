// mystl/bitmap.hpp -- 自编位图，用于 Huffman 位串与有效长度
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>

#include "vector.hpp"

namespace mystl {

class bitmap {
public:
    bitmap() = default;

    explicit bitmap(std::size_t nbits, bool value = false) { resize(nbits, value); }

    std::size_t size() const noexcept { return m_bits; }
    bool empty() const noexcept { return m_bits == 0; }

    void resize(std::size_t nbits, bool value = false) {
        std::size_t words = (nbits + 63) / 64;
        m_words.resize(words, value ? ~std::uint64_t(0) : std::uint64_t(0));
        m_bits = nbits;
    }

    void set(std::size_t i, bool value = true) {
        if (i >= m_bits) throw std::out_of_range("mystl::bitmap::set");
        std::uint64_t mask = std::uint64_t(1) << (i % 64);
        if (value)
            m_words[i / 64] |= mask;
        else
            m_words[i / 64] &= ~mask;
    }

    bool test(std::size_t i) const {
        if (i >= m_bits) throw std::out_of_range("mystl::bitmap::test");
        return (m_words[i / 64] >> (i % 64)) & 1u;
    }

    void push(bool bit) {
        if (m_bits % 64 == 0) m_words.push_back(0);
        ++m_bits;
        set(m_bits - 1, bit);
    }

    void append(const bitmap& other) {
        if (m_bits % 64 != 0) {
            // 先补齐到字边界再逐位追加，避免跨字错位
        }
        for (std::size_t i = 0; i < other.size(); ++i) push(other.test(i));
    }

    void clear() {
        m_words.clear();
        m_bits = 0;
    }

    std::size_t count_ones() const {
        std::size_t c = 0;
        for (std::size_t i = 0; i < m_bits; ++i)
            if (test(i)) ++c;
        return c;
    }

    // 按位输出 0/1 串；nbits 为 0 时输出全部
    std::string to_string(std::size_t nbits = 0) const {
        std::size_t n = (nbits == 0 || nbits > m_bits) ? m_bits : nbits;
        std::string s;
        s.reserve(n);
        for (std::size_t i = 0; i < n; ++i) s.push_back(test(i) ? '1' : '0');
        return s;
    }

private:
    vector<std::uint64_t> m_words;
    std::size_t m_bits = 0;
};

}  // namespace mystl
