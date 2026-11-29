// exp/exp4/main.cpp -- 百万条计量检测记录排序
// 在自编向量上实现希尔、快速、归并、堆排序与直接插入排序，测比较/搬移次数与耗时，
// 按绝对误差升序导出完整清单，并统计 P50/P95/P99、最大绝对误差与超差数。
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>

#include "../../mystl/bitmap.hpp"
#include "../../mystl/sort.hpp"
#include "../../mystl/vector.hpp"

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

void enable_utf8_console() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

struct Record {
    int id;       // 唯一编号，1..n
    int station;  // 工位 1..64
    int error;    // 带符号误差，单位 μm
};

inline int abs_error(const Record& r) { return r.error < 0 ? -r.error : r.error; }

struct AbsErrorLess {
    bool operator()(const Record& a, const Record& b) const {
        return abs_error(a) < abs_error(b);
    }
};

struct Summary {
    std::size_t n = 0;
    int p50 = 0;
    int p95 = 0;
    int p99 = 0;
    int max_abs = 0;
    long long over = 0;  // |误差| > 100 μm 的记录数
};

// 最近秩法：第 ceil(p*n) 项，位置从 1 开始
int percentile(const mystl::vector<Record>& sorted, double p) {
    std::size_t n = sorted.size();
    if (n == 0) return 0;
    std::size_t pos = static_cast<std::size_t>(std::ceil(p * static_cast<double>(n)));
    if (pos < 1) pos = 1;
    if (pos > n) pos = n;
    return abs_error(sorted[pos - 1]);
}

Summary summarize(const mystl::vector<Record>& sorted) {
    Summary s;
    s.n = sorted.size();
    s.p50 = percentile(sorted, 0.50);
    s.p95 = percentile(sorted, 0.95);
    s.p99 = percentile(sorted, 0.99);
    s.over = 0;
    long long maxv = 0;
    for (const Record& r : sorted) {
        long long a = abs_error(r);
        if (a > maxv) maxv = a;
        if (a > 100) ++s.over;
    }
    s.max_abs = static_cast<int>(maxv);
    return s;
}

bool load_records(const std::string& path, mystl::vector<Record>& out, std::string& err) {
    std::ifstream f(path);
    if (!f) {
        err = "无法打开 " + path;
        return false;
    }
    out.clear();
    long long n = 0;
    if (!(f >> n) || n < 0) {
        err = "首行应为记录数 n";
        return false;
    }
    out.reserve(static_cast<std::size_t>(n));

    // 编号应为 1..n 且唯一，用自编位图校验
    mystl::bitmap seen(static_cast<std::size_t>(n), false);
    for (long long i = 0; i < n; ++i) {
        Record r{};
        if (!(f >> r.id >> r.station >> r.error)) {
            err = "记录行数不足，期望 " + std::to_string(n) + " 条";
            return false;
        }
        if (r.id < 1 || r.id > n) {
            err = "编号越界：" + std::to_string(r.id);
            return false;
        }
        if (seen.test(static_cast<std::size_t>(r.id - 1))) {
            err = "编号重复：" + std::to_string(r.id);
            return false;
        }
        seen.set(static_cast<std::size_t>(r.id - 1), true);
        out.push_back(r);
    }
    return true;
}

bool export_records(const std::string& path, const mystl::vector<Record>& v) {
    std::filesystem::path p(path);
    if (p.has_parent_path()) std::filesystem::create_directories(p.parent_path());
    std::ofstream f(path);
    if (!f) return false;
    f << v.size() << "\n";
    for (const Record& r : v) f << r.id << ' ' << r.station << ' ' << r.error << "\n";
    return true;
}

template <class Fn>
double time_once_ms(Fn&& fn) {
    auto t0 = std::chrono::steady_clock::now();
    fn();
    auto t1 = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(t1 - t0).count();
}

bool is_sorted_by_abs(const mystl::vector<Record>& v) {
    for (std::size_t i = 1; i < v.size(); ++i) {
        if (abs_error(v[i - 1]) > abs_error(v[i])) return false;
    }
    return true;
}

struct SortOutcome {
    mystl::SortStats stats;
    double median_ms = 0.0;
    bool sorted = false;
};

// 从同一原始序列的副本开始，计时三次取中位数
template <class SortFn>
SortOutcome measure(const mystl::vector<Record>& base, SortFn sort_fn) {
    SortOutcome o;
    double times[3] = {0, 0, 0};
    AbsErrorLess less;
    for (int rep = 0; rep < 3; ++rep) {
        mystl::vector<Record> work = base;  // 复制不计入计时
        mystl::SortStats st;
        times[rep] = time_once_ms([&] { sort_fn(work, less, st); });
        if (rep == 0) {
            o.sorted = is_sorted_by_abs(work);
        }
        o.stats = st;
    }
    std::sort(times, times + 3);
    o.median_ms = times[1];
    return o;
}

std::string resolve_data_dir(const std::string& explicit_dir) {
    if (!explicit_dir.empty()) return explicit_dir;
    const char* cands[] = {"exp/exp4/data", "data", "../exp/exp4/data"};
    for (const char* c : cands) {
        if (std::filesystem::exists(std::string(c) + "/benchmark")) return c;
    }
    return "exp/exp4/data";
}

// 读取 expected_summary.txt，用于自校验
struct ExpectedRow {
    long long n = 0;
    int p50 = 0, p95 = 0, p99 = 0, max_abs = 0;
    long long over = 0;
    bool valid = false;
};

bool load_expected(const std::string& path, mystl::vector<ExpectedRow>& rows) {
    std::ifstream f(path);
    if (!f) return false;
    std::string line;
    std::getline(f, line);  // 表头
    while (std::getline(f, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
        if (line.empty()) continue;
        ExpectedRow r;
        if (std::sscanf(line.c_str(), "%lld %d %d %d %d %lld", &r.n, &r.p50, &r.p95, &r.p99,
                        &r.max_abs, &r.over) == 6) {
            r.valid = true;
            rows.push_back(r);
        }
    }
    return !rows.empty();
}

const ExpectedRow* find_expected(const mystl::vector<ExpectedRow>& rows, long long n) {
    for (const ExpectedRow& r : rows)
        if (r.n == n) return &r;
    return nullptr;
}

// 演示：8 条记录的希尔排序，打印每趟增量后的绝对误差序列
void demo_shell_passes(const mystl::vector<Record>& demo) {
    std::printf("===== 演示：8 条记录的希尔排序（增量 2^k-1：7 → 3 → 1）=====\n");
    std::printf("原始绝对误差: ");
    for (const Record& r : demo) std::printf("%d ", abs_error(r));
    std::printf("\n");

    const char* expect[] = {"4 1 7 2 6 3 5 8", "2 1 3 4 6 7 5 8", "1 2 3 4 5 6 7 8"};
    int pass = 0;
    bool all_pass = true;

    mystl::vector<Record> work = demo;
    mystl::SortStats st;
    AbsErrorLess less;
    mystl::shell_sort(work, less, st, [&](std::size_t gap) {
        std::string seq;
        for (const Record& r : work) {
            if (!seq.empty()) seq.push_back(' ');
            seq += std::to_string(abs_error(r));
        }
        const char* want = (pass < 3) ? expect[pass] : "";
        bool ok = (seq == want);
        if (!ok) all_pass = false;
        std::printf("增量 %zu 后: %s    （期望 %s，%s）\n", gap, seq.c_str(), want,
                    ok ? "一致" : "不一致");
        ++pass;
    });
    std::printf("每趟结果与任务书一致: %s\n\n", all_pass ? "是" : "否");
}

void demo_stats(const std::string& data_dir, const mystl::vector<ExpectedRow>& expected) {
    std::printf("===== 演示：8 条记录的统计（readings_demo.txt）=====\n");
    mystl::vector<Record> demo;
    std::string err;
    std::string path = data_dir + "/readings_demo.txt";
    if (!load_records(path, demo, err)) {
        std::printf("%s\n", err.c_str());
        return;
    }
    demo_shell_passes(demo);

    mystl::vector<Record> work = demo;
    mystl::SortStats st;
    AbsErrorLess less;
    mystl::shell_sort(work, less, st);
    Summary s = summarize(work);
    std::printf("排序清单: ");
    for (const Record& r : work) std::printf("%d/%d/%+d ", r.id, r.station, r.error);
    std::printf("\n");
    std::printf("P50=%d P95=%d P99=%d MAX=%d OUT=%lld\n", s.p50, s.p95, s.p99, s.max_abs, s.over);
    const ExpectedRow* e = find_expected(expected, 8);
    if (e) {
        bool ok = (e->p50 == s.p50 && e->p95 == s.p95 && e->p99 == s.p99 &&
                   e->max_abs == s.max_abs && e->over == s.over);
        std::printf("与 expected_summary.txt 一致: %s\n", ok ? "是" : "否");
    }

    std::string out = data_dir + "/../out/readings_demo_sorted.txt";
    if (export_records(out, work)) std::printf("已导出完整清单: %s\n", out.c_str());
    std::printf("\n");
}

void run_benchmarks(const std::string& data_dir, const mystl::vector<ExpectedRow>& expected,
                    std::FILE* csv) {
    struct Algo {
        const char* name;
        mystl::SortStats (*dummy)();
    };
    (void)sizeof(Algo);

    const char* arrangements[] = {"random", "nearly_sorted", "by_station"};
    const long long sizes[] = {10000, 100000, 1000000};

    std::printf("===== 九份基准（乱序 / 近乎有序 / 按工位分段有序 × 1万 / 10万 / 100万）=====\n");
    std::printf("%-14s %-8s %-8s %14s %14s %12s %8s\n", "数据", "规模", "算法", "比较次数",
                "搬移次数", "中位耗时(ms)", "有序");
    std::printf("%s\n", std::string(90, '-').c_str());

    if (csv) std::fprintf(csv, "arrangement,n,algorithm,comparisons,moves,median_ms,aux_space,sorted\n");

    for (const char* arr : arrangements) {
        for (long long n : sizes) {
            std::string path = data_dir + "/benchmark/" + arr + "_" + std::to_string(n) + ".txt";
            mystl::vector<Record> base;
            std::string err;
            if (!load_records(path, base, err)) {
                std::printf("跳过 %s：%s\n", path.c_str(), err.c_str());
                continue;
            }

            struct Item {
                const char* name;
                const char* aux;
                SortOutcome outcome;
            };
            mystl::vector<Item> items;
            items.push_back(Item{"希尔", "O(1)", {}});
            items.push_back(Item{"快速", "O(log n)", {}});
            items.push_back(Item{"归并", "O(n)", {}});
            items.push_back(Item{"堆", "O(1)", {}});

            items[0].outcome = measure(base, [](mystl::vector<Record>& v, AbsErrorLess& l,
                                                mystl::SortStats& s) { mystl::shell_sort(v, l, s); });
            items[1].outcome = measure(base, [](mystl::vector<Record>& v, AbsErrorLess& l,
                                                mystl::SortStats& s) { mystl::quick_sort(v, l, s); });
            items[2].outcome = measure(base, [](mystl::vector<Record>& v, AbsErrorLess& l,
                                                mystl::SortStats& s) { mystl::merge_sort(v, l, s); });
            items[3].outcome = measure(base, [](mystl::vector<Record>& v, AbsErrorLess& l,
                                                mystl::SortStats& s) { mystl::heap_sort(v, l, s); });

            for (const Item& it : items) {
                std::printf("%-14s %-8lld %-8s %14lld %14lld %12.3f %8s\n", arr, n, it.name,
                            it.outcome.stats.comparisons, it.outcome.stats.moves,
                            it.outcome.median_ms, it.outcome.sorted ? "是" : "否");
                if (csv)
                    std::fprintf(csv, "%s,%lld,%s,%lld,%lld,%.3f,%s,%s\n", arr, n, it.name,
                                 it.outcome.stats.comparisons, it.outcome.stats.moves,
                                 it.outcome.median_ms, it.aux, it.outcome.sorted ? "yes" : "no");
            }

            // 统计量校验（用希尔排序结果）
            mystl::vector<Record> sorted_copy = base;
            mystl::SortStats st;
            AbsErrorLess less;
            mystl::shell_sort(sorted_copy, less, st);
            Summary s = summarize(sorted_copy);
            const ExpectedRow* e = find_expected(expected, n);
            bool ok = true;
            if (e) {
                ok = (e->p50 == s.p50 && e->p95 == s.p95 && e->p99 == s.p99 &&
                      e->max_abs == s.max_abs && e->over == s.over);
            }
            std::printf("  → 统计: P50=%d P95=%d P99=%d MAX=%d OUT=%lld，与参考值 %s\n", s.p50,
                        s.p95, s.p99, s.max_abs, s.over, e ? (ok ? "一致" : "不一致") : "无法比对");
            std::printf("\n");

            if (n == 1000000 && std::strcmp(arr, "random") == 0) {
                std::string out = data_dir + "/../out/random_1000000_sorted.txt";
                if (export_records(out, sorted_copy))
                    std::printf("已导出百万条完整清单: %s\n\n", out.c_str());
            }
        }
    }
}

void compare_with_insertion(const std::string& data_dir, std::FILE* csv) {
    std::printf("===== 希尔排序 vs 直接插入排序（1 万条三种输入）=====\n");
    std::printf("%-14s %-10s %14s %14s %12s\n", "数据", "算法", "比较次数", "搬移次数", "中位耗时(ms)");
    std::printf("%s\n", std::string(72, '-').c_str());
    const char* arrangements[] = {"random", "nearly_sorted", "by_station"};
    for (const char* arr : arrangements) {
        std::string path = data_dir + "/benchmark/" + arr + "_10000.txt";
        mystl::vector<Record> base;
        std::string err;
        if (!load_records(path, base, err)) continue;

        SortOutcome ins = measure(base, [](mystl::vector<Record>& v, AbsErrorLess& l,
                                           mystl::SortStats& s) { mystl::insertion_sort(v, l, s); });
        SortOutcome sh = measure(base, [](mystl::vector<Record>& v, AbsErrorLess& l,
                                          mystl::SortStats& s) { mystl::shell_sort(v, l, s); });

        std::printf("%-14s %-10s %14lld %14lld %12.3f\n", arr, "直接插入", ins.stats.comparisons,
                    ins.stats.moves, ins.median_ms);
        std::printf("%-14s %-10s %14lld %14lld %12.3f\n", arr, "希尔", sh.stats.comparisons,
                    sh.stats.moves, sh.median_ms);
        double ratio = ins.stats.comparisons > 0
                           ? static_cast<double>(ins.stats.comparisons) / sh.stats.comparisons
                           : 0.0;
        std::printf("  → 直接插入比较次数是希尔的 %.2f 倍\n\n", ratio);
        if (csv)
            std::fprintf(csv, "%s,10000,insertion,%lld,%lld,%.3f,O(1),yes\n", arr,
                         ins.stats.comparisons, ins.stats.moves, ins.median_ms);
    }
}

int sort_single_file(const std::string& in_path, const std::string& out_path) {
    mystl::vector<Record> data;
    std::string err;
    if (!load_records(in_path, data, err)) {
        std::printf("%s\n", err.c_str());
        return 1;
    }
    mystl::SortStats st;
    AbsErrorLess less;
    double ms = time_once_ms([&] { mystl::shell_sort(data, less, st); });
    Summary s = summarize(data);
    std::printf("记录数: %zu，希尔排序耗时 %.3f ms\n", s.n, ms);
    std::printf("P50=%d P95=%d P99=%d MAX=%d OUT=%lld\n", s.p50, s.p95, s.p99, s.max_abs, s.over);
    if (export_records(out_path, data)) std::printf("已导出: %s\n", out_path.c_str());
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    enable_utf8_console();

    // 用法：exp4                        演示 + 九份基准
    //       exp4 <输入文件> [输出文件]   单文件排序并统计
    //       exp4 --demo-only             只跑小样例演示
    std::string in_path, out_path, data_dir;
    bool demo_only = false;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--demo-only") {
            demo_only = true;
        } else if (a == "--data" && i + 1 < argc) {
            data_dir = argv[++i];
        } else if (in_path.empty()) {
            in_path = a;
        } else if (out_path.empty()) {
            out_path = a;
        }
    }

    data_dir = resolve_data_dir(data_dir);

    if (!in_path.empty()) {
        if (out_path.empty()) out_path = "exp/exp4/out/sorted.txt";
        return sort_single_file(in_path, out_path);
    }

    mystl::vector<ExpectedRow> expected;
    load_expected(data_dir + "/expected_summary.txt", expected);

    demo_stats(data_dir, expected);
    if (demo_only) return 0;

    std::filesystem::create_directories("exp/exp4/out");
    std::FILE* csv = std::fopen("exp/exp4/out/benchmark_results.csv", "wb");
    if (csv) std::fprintf(csv, "\xEF\xBB\xBF");  // UTF-8 BOM，便于 Excel 打开

    compare_with_insertion(data_dir, csv);
    run_benchmarks(data_dir, expected, csv);

    if (csv) std::fclose(csv);
    std::printf("结果已写入 exp/exp4/out/benchmark_results.csv\n");
    return 0;
}
