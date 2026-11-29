// mystl/sort.hpp -- 在自编向量上实现的插入、希尔、快速、归并、堆排序
// 统一口径：一次元素赋值记 1 次搬移；一次 swap 记 3 次搬移；一次 less 调用记 1 次比较。
#pragma once
#include <cstddef>
#include <utility>

#include "vector.hpp"

namespace mystl {

struct SortStats {
    long long comparisons = 0;
    long long moves = 0;

    void reset() {
        comparisons = 0;
        moves = 0;
    }
};

namespace detail {

template <class T, class Less>
inline bool less_then(Less& less, const T& a, const T& b, SortStats& st) {
    ++st.comparisons;
    return less(a, b);
}

template <class T>
inline void swap_move(T& a, T& b, SortStats& st) {
    T tmp = std::move(a);
    a = std::move(b);
    b = std::move(tmp);
    st.moves += 3;
}

template <class T>
inline void assign_move(T& dst, T&& src, SortStats& st) {
    dst = std::move(src);
    ++st.moves;
}

}  // namespace detail

// 前置声明（模板内部递归调用需要的符号）
template <class T, class Less>
void quick_impl(vector<T>& a, std::size_t lo, std::size_t hi, Less& less, SortStats& st);

template <class T, class Less>
void merge_impl(vector<T>& a, vector<T>& buf, std::size_t lo, std::size_t hi, Less& less,
                SortStats& st);

template <class T, class Less>
void sift_down(vector<T>& a, std::size_t i, std::size_t n, Less& less, SortStats& st);

// ---------- 直接插入排序 ----------
template <class T, class Less>
void insertion_sort(vector<T>& a, Less less, SortStats& st) {
    std::size_t n = a.size();
    for (std::size_t i = 1; i < n; ++i) {
        T key = a[i];
        ++st.moves;
        std::size_t j = i;
        while (j > 0 && detail::less_then(less, key, a[j - 1], st)) {
            detail::assign_move(a[j], std::move(a[j - 1]), st);
            --j;
        }
        detail::assign_move(a[j], std::move(key), st);
    }
}

// ---------- 希尔排序（教材 2^k-1 增量） ----------
// 增量序列从大到小：…, 15, 7, 3, 1
template <class T, class Less>
void shell_sort(vector<T>& a, Less less, SortStats& st) {
    shell_sort(a, less, st, [](std::size_t) {});
}

// on_pass(gap) 在每一趟增量结束后回调，用于演示每趟结果
template <class T, class Less, class OnPass>
void shell_sort(vector<T>& a, Less less, SortStats& st, OnPass on_pass) {
    std::size_t n = a.size();
    if (n < 2) return;

    // 先求出最大的 2^k-1 < n
    std::size_t max_gap = 1;
    while (max_gap * 2 + 1 < n) max_gap = max_gap * 2 + 1;

    for (std::size_t gap = max_gap; gap > 0; gap = (gap - 1) / 2) {
        for (std::size_t i = gap; i < n; ++i) {
            T key = a[i];
            ++st.moves;
            std::size_t j = i;
            while (j >= gap && detail::less_then(less, key, a[j - gap], st)) {
                detail::assign_move(a[j], std::move(a[j - gap]), st);
                j -= gap;
            }
            detail::assign_move(a[j], std::move(key), st);
        }
        on_pass(gap);
        if (gap == 1) break;  // (1-1)/2 == 0，循环自然结束
    }
}

// ---------- 快速排序（三数取中 + 小区间递归） ----------
template <class T, class Less>
void quick_sort(vector<T>& a, Less less, SortStats& st) {
    if (a.size() < 2) return;
    quick_impl(a, 0, a.size() - 1, less, st);
}

template <class T, class Less>
void quick_impl(vector<T>& a, std::size_t lo, std::size_t hi, Less& less, SortStats& st) {
    while (lo < hi) {
        if (hi - lo < 16) {
            // 小区间用插入排序收尾，减少递归开销
            for (std::size_t i = lo + 1; i <= hi; ++i) {
                T key = a[i];
                ++st.moves;
                std::size_t j = i;
                while (j > lo && detail::less_then(less, key, a[j - 1], st)) {
                    detail::assign_move(a[j], std::move(a[j - 1]), st);
                    --j;
                }
                detail::assign_move(a[j], std::move(key), st);
            }
            return;
        }

        // 三数取中
        std::size_t mid = lo + (hi - lo) / 2;
        if (detail::less_then(less, a[mid], a[lo], st)) detail::swap_move(a[mid], a[lo], st);
        if (detail::less_then(less, a[hi], a[lo], st)) detail::swap_move(a[hi], a[lo], st);
        if (detail::less_then(less, a[hi], a[mid], st)) detail::swap_move(a[hi], a[mid], st);
        // 此时 a[lo] <= a[mid] <= a[hi]
        T pivot = a[mid];
        ++st.moves;
        detail::swap_move(a[mid], a[hi - 1], st);

        std::size_t i = lo;
        std::size_t j = hi - 1;
        for (;;) {
            while (detail::less_then(less, a[++i], pivot, st)) {
            }
            while (detail::less_then(less, pivot, a[--j], st)) {
            }
            if (i >= j) break;
            detail::swap_move(a[i], a[j], st);
        }
        detail::swap_move(a[i], a[hi - 1], st);

        // 先递归较小的一侧，控制递归深度
        if (i - lo < hi - i) {
            quick_impl(a, lo, i - 1, less, st);
            lo = i + 1;
        } else {
            quick_impl(a, i + 1, hi, less, st);
            hi = i - 1;
        }
        (void)pivot;
    }
}

// ---------- 归并排序（自顶向下，辅助数组 O(n)） ----------
template <class T, class Less>
void merge_sort(vector<T>& a, Less less, SortStats& st) {
    std::size_t n = a.size();
    if (n < 2) return;
    vector<T> buf(n);
    merge_impl(a, buf, 0, n, less, st);
}

template <class T, class Less>
void merge_impl(vector<T>& a, vector<T>& buf, std::size_t lo, std::size_t hi, Less& less,
                SortStats& st) {
    if (hi - lo < 2) return;
    std::size_t mid = lo + (hi - lo) / 2;
    merge_impl(a, buf, lo, mid, less, st);
    merge_impl(a, buf, mid, hi, less, st);

    // 已经有序则跳过合并
    if (!detail::less_then(less, a[mid], a[mid - 1], st)) return;

    std::size_t i = lo, j = mid, k = lo;
    while (i < mid && j < hi) {
        if (detail::less_then(less, a[j], a[i], st)) {
            buf[k] = a[j];
            ++st.moves;
            ++j;
        } else {
            buf[k] = a[i];
            ++st.moves;
            ++i;
        }
        ++k;
    }
    while (i < mid) {
        buf[k] = a[i];
        ++st.moves;
        ++i;
        ++k;
    }
    while (j < hi) {
        buf[k] = a[j];
        ++st.moves;
        ++j;
        ++k;
    }
    for (std::size_t t = lo; t < hi; ++t) {
        a[t] = buf[t];
        ++st.moves;
    }
}

// ---------- 堆排序（原地，O(1) 辅助空间） ----------
template <class T, class Less>
void heap_sort(vector<T>& a, Less less, SortStats& st) {
    std::size_t n = a.size();
    if (n < 2) return;

    // 建大顶堆
    for (std::size_t i = n / 2; i-- > 0;) sift_down(a, i, n, less, st);

    for (std::size_t end = n; end > 1; --end) {
        detail::swap_move(a[0], a[end - 1], st);
        sift_down(a, 0, end - 1, less, st);
    }
}

template <class T, class Less>
void sift_down(vector<T>& a, std::size_t i, std::size_t n, Less& less, SortStats& st) {
    for (;;) {
        std::size_t l = i * 2 + 1;
        std::size_t r = l + 1;
        std::size_t big = i;
        if (l < n && detail::less_then(less, a[big], a[l], st)) big = l;
        if (r < n && detail::less_then(less, a[big], a[r], st)) big = r;
        if (big == i) break;
        detail::swap_move(a[i], a[big], st);
        i = big;
    }
}

}  // namespace mystl
