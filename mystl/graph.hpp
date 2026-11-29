// mystl/graph.hpp -- 自编邻接矩阵图，校园导航使用
#pragma once
#include <cstddef>

#include "vector.hpp"

namespace mystl {

// W 为权值类型，要求存在 W() 表示"无边"（校园导航用正整数距离，0 表示无边）
template <class W>
class graph {
public:
    graph() = default;

    explicit graph(std::size_t n) { reset(n); }

    void reset(std::size_t n) {
        m_n = n;
        m_adj.assign(n * n, W());
    }

    std::size_t order() const noexcept { return m_n; }

    // 双向道路录入一次，矩阵中写两个方向
    void add_undirected_edge(std::size_t u, std::size_t v, const W& w) {
        m_adj[u * m_n + v] = w;
        m_adj[v * m_n + u] = w;
    }

    void set_edge(std::size_t u, std::size_t v, const W& w) { m_adj[u * m_n + v] = w; }

    void remove_undirected_edge(std::size_t u, std::size_t v) {
        m_adj[u * m_n + v] = W();
        m_adj[v * m_n + u] = W();
    }

    bool has_edge(std::size_t u, std::size_t v) const { return !(m_adj[u * m_n + v] == W()); }

    const W& weight(std::size_t u, std::size_t v) const { return m_adj[u * m_n + v]; }

    std::size_t degree(std::size_t u) const {
        std::size_t d = 0;
        for (std::size_t v = 0; v < m_n; ++v)
            if (has_edge(u, v)) ++d;
        return d;
    }

    // 邻接矩阵的空间开销（字节），报告用
    std::size_t storage_bytes() const { return m_adj.size() * sizeof(W); }

private:
    std::size_t m_n = 0;
    vector<W> m_adj;
};

}  // namespace mystl
