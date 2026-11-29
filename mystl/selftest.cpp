// mystl/selftest.cpp -- 自编数据结构自检
// 用标准库容器作为对照，随机插入/删除/查询，交互结果必须完全一致；
// 并对 AVL、红黑树、B 树的平衡性质做结构性校验。
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <functional>
#include <queue>
#include <random>
#include <set>

#include "avl.hpp"
#include "binary_heap.hpp"
#include "bitmap.hpp"
#include "bst.hpp"
#include "btree.hpp"
#include "hash_table.hpp"
#include "leftist_heap.hpp"
#include "list.hpp"
#include "queue.hpp"
#include "red_black_tree.hpp"
#include "skip_list.hpp"
#include "sort.hpp"
#include "splay_tree.hpp"
#include "stack.hpp"
#include "vector.hpp"

namespace {

int g_pass = 0;
int g_fail = 0;

void check(bool cond, const char* what) {
    if (cond) {
        ++g_pass;
        std::printf("  [PASS] %s\n", what);
    } else {
        ++g_fail;
        std::printf("  [FAIL] %s\n", what);
    }
}

void section(const char* name) { std::printf("\n== %s ==\n", name); }

void test_vector() {
    section("vector");
    mystl::vector<int> v;
    for (int i = 0; i < 100; ++i) v.push_back(i);
    bool ok = v.size() == 100;
    for (int i = 0; i < 100; ++i) ok = ok && v[i] == i;
    v.insert(0, -1);
    ok = ok && v[0] == -1 && v.size() == 101;
    v.erase(0);
    ok = ok && v.size() == 100 && v[99] == 99;
    mystl::vector<int> copy = v;
    ok = ok && copy.size() == 100 && copy[50] == 50;
    copy.resize(10);
    ok = ok && copy.size() == 10;
    check(ok, "push/insert/erase/copy/resize");
}

void test_list_stack_queue() {
    section("list / stack / queue");
    mystl::list<int> l;
    for (int i = 0; i < 10; ++i) l.push_back(i);
    l.push_front(-1);
    int expect = -1;
    bool ok = l.size() == 11;
    for (int x : l) ok = ok && x == expect++;
    check(ok, "list 迭代顺序与 size");

    mystl::stack<int> s;
    for (int i = 0; i < 5; ++i) s.push(i);
    ok = s.size() == 5 && s.top() == 4;
    s.pop();
    ok = ok && s.top() == 3;
    check(ok, "stack LIFO");

    mystl::queue<int> q;
    for (int i = 0; i < 5; ++i) q.push(i);
    ok = q.size() == 5 && q.front() == 0 && q.back() == 4;
    q.pop();
    ok = ok && q.front() == 1;
    check(ok, "queue FIFO");
}

void test_bitmap() {
    section("bitmap");
    mystl::bitmap b;
    for (int i = 0; i < 100; ++i) b.push(i % 3 == 0);
    bool ok = b.size() == 100;
    for (int i = 0; i < 100; ++i) ok = ok && b.test(i) == (i % 3 == 0);
    ok = ok && b.to_string().size() == 100;
    ok = ok && b.count_ones() == 34;
    check(ok, "push/test/count_ones/to_string");
}

void test_heaps() {
    section("binary_heap / leftist_heap");
    std::mt19937 rng(12345);
    std::priority_queue<int, std::vector<int>, std::greater<int>> ref;
    mystl::binary_heap<int, std::greater<int>> h;
    mystl::leftist_heap<int, std::greater<int>> lh;
    for (int i = 0; i < 2000; ++i) {
        int v = static_cast<int>(rng() % 100000);
        ref.push(v);
        h.push(v);
        lh.push(v);
    }
    bool ok_bh = true, ok_lh = true;
    while (!ref.empty()) {
        ok_bh = ok_bh && h.top() == ref.top();
        ok_lh = ok_lh && lh.top() == ref.top();
        h.pop();
        lh.pop();
        ref.pop();
    }
    ok_bh = ok_bh && h.empty();
    ok_lh = ok_lh && lh.empty();
    check(ok_bh, "binary_heap 与 std::priority_queue 逐项一致");
    check(ok_lh, "leftist_heap 与 std::priority_queue 逐项一致");
}

// 所有有序集合结构与 std::set 对照
template <class Container>
void test_ordered(const char* name, Container& c) {
    std::set<int> ref;
    std::mt19937 rng(777);
    bool consistent = true;
    for (int step = 0; step < 4000; ++step) {
        int key = static_cast<int>(rng() % 500);
        int op = static_cast<int>(rng() % 3);
        if (op == 0) {
            bool a = c.insert(key);
            bool b = ref.insert(key).second;
            if (a != b) consistent = false;
        } else if (op == 1) {
            bool a = c.erase(key);
            bool b = ref.erase(key) > 0;
            if (a != b) consistent = false;
        } else {
            if (c.contains(key) != (ref.count(key) > 0)) consistent = false;
        }
        if (c.size() != ref.size()) consistent = false;
        if (!consistent) break;
    }
    if (consistent && c.size() == ref.size()) {
        // 中序遍历顺序必须与 std::set 一致
        std::vector<int> mine;
        c.inorder([&](const int& k) { mine.push_back(k); });
        std::vector<int> theirs(ref.begin(), ref.end());
        consistent = (mine == theirs);
    }
    check(consistent, name);
}

void test_trees() {
    section("bst / avl / splay / red_black / btree / skiplist");
    {
        mystl::bst<int> t;
        test_ordered("bst 与 std::set 一致", t);
    }
    {
        mystl::avl_tree<int> t;
        test_ordered("avl_tree 与 std::set 一致", t);
        // 再插入有序序列，检查平衡性
        mystl::avl_tree<int> a;
        for (int i = 0; i < 1000; ++i) a.insert(i);
        double h = static_cast<double>(a.height());
        double ideal = std::log2(static_cast<double>(a.size()) + 1.0);
        check(a.height() <= 1.5 * ideal + 1, "avl_tree 高度接近 log2(n)");
    }
    {
        mystl::splay_tree<int> t;
        test_ordered("splay_tree 与 std::set 一致", t);
    }
    {
        mystl::red_black_tree<int> t;
        std::set<int> ref;
        std::mt19937 rng(2024);
        bool consistent = true;
        for (int step = 0; step < 4000; ++step) {
            int key = static_cast<int>(rng() % 400);
            if (rng() % 2) {
                bool a = t.insert(key);
                bool b = ref.insert(key).second;
                if (a != b) consistent = false;
            } else {
                bool a = t.erase(key);
                bool b = ref.erase(key) > 0;
                if (a != b) consistent = false;
            }
            if (!t.validate()) consistent = false;
            if (!consistent) break;
        }
        consistent = consistent && t.size() == ref.size();
        check(consistent, "red_black_tree 增删后红黑性质与集合一致");
    }
    {
        mystl::btree<int, 3> t;
        std::set<int> ref;
        std::mt19937 rng(99);
        bool consistent = true;
        for (int i = 0; i < 2000; ++i) {
            int key = static_cast<int>(rng() % 1000);
            bool a = t.insert(key);
            bool b = ref.insert(key).second;
            if (a != b) consistent = false;
        }
        consistent = consistent && t.validate() && t.size() == ref.size();
        std::vector<int> mine;
        t.inorder([&](const int& k) { mine.push_back(k); });
        std::vector<int> theirs(ref.begin(), ref.end());
        consistent = consistent && (mine == theirs);
        check(consistent, "btree(3) 插入后结构与中序与 std::set 一致");
    }
    {
        mystl::skip_list<int> t;
        test_ordered("skip_list 与 std::set 一致", t);
    }
}

void test_hash_table() {
    section("hash_table");
    mystl::hash_table<int, int> ht;
    std::set<int> ref;
    std::mt19937 rng(31337);
    bool consistent = true;
    for (int step = 0; step < 4000; ++step) {
        int key = static_cast<int>(rng() % 300);
        int op = static_cast<int>(rng() % 3);
        if (op == 0) {
            ht.insert(key, key * 2);
            ref.insert(key);
        } else if (op == 1) {
            bool a = ht.erase(key);
            bool b = ref.erase(key) > 0;
            if (a != b) consistent = false;
        } else {
            const int* v = ht.find(key);
            bool has = (v != nullptr);
            if (has != (ref.count(key) > 0)) consistent = false;
            if (has && *v != key * 2) consistent = false;
        }
        if (ht.size() != ref.size()) consistent = false;
        if (!consistent) break;
    }
    check(consistent, "hash_table 增删查与 std::set 一致");
    check(ht.load_factor() <= 1.0, "装载因子不超过 1（触发再散列）");
}

void test_sorts() {
    section("sort（插入/希尔/快速/归并/堆）");
    std::mt19937 rng(4242);
    bool all_ok = true;
    for (int trial = 0; trial < 20; ++trial) {
        std::size_t n = 1 + rng() % 500;
        mystl::vector<int> base;
        std::vector<int> ref;
        for (std::size_t i = 0; i < n; ++i) {
            int v = static_cast<int>(rng() % 1000);
            base.push_back(v);
            ref.push_back(v);
        }
        std::sort(ref.begin(), ref.end());

        auto verify = [&](const char* name, void (*fn)(mystl::vector<int>&,
                                                       std::less<int>, mystl::SortStats&)) {
            mystl::vector<int> w = base;
            mystl::SortStats st;
            fn(w, std::less<int>(), st);
            bool ok = (w.size() == ref.size());
            for (std::size_t i = 0; ok && i < ref.size(); ++i) ok = (w[i] == ref[i]);
            if (!ok) {
                std::printf("    %s 结果错误（n=%zu）\n", name, n);
                all_ok = false;
            }
        };
        verify("insertion", mystl::insertion_sort<int, std::less<int>>);
        verify("shell", mystl::shell_sort<int, std::less<int>>);
        verify("quick", mystl::quick_sort<int, std::less<int>>);
        verify("merge", mystl::merge_sort<int, std::less<int>>);
        verify("heap", mystl::heap_sort<int, std::less<int>>);
    }
    check(all_ok, "五种排序在 20 组随机数据上与 std::sort 结果一致");
}

}  // namespace

int main() {
    std::printf("mystl 自检（标准库仅用于对照）\n");
    test_vector();
    test_list_stack_queue();
    test_bitmap();
    test_heaps();
    test_trees();
    test_hash_table();
    test_sorts();

    std::printf("\n合计: %d 通过, %d 失败\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
