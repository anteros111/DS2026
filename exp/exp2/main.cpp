// exp/exp2/main.cpp -- Huffman 文本编解码
// 自编二叉树 + 完全二叉堆优先级队列建树，自编位图存位串与有效长度，再解码验证。
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>

#include "../../mystl/binary_heap.hpp"
#include "../../mystl/binary_tree.hpp"
#include "../../mystl/bitmap.hpp"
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

struct TreeNode {
    long long weight;  // 叶结点为字母频数，内部结点为子树权重和
    int ch;            // 叶结点为 'a'..'z'，内部结点为 -1
};

struct Entry {
    long long weight;
    int ch;
    mystl::binary_tree<TreeNode>* tree;
};

// 小顶堆比较：权重小者优先；同权重按字母序，保证码表可复现
struct EntryCompare {
    bool operator()(const Entry& a, const Entry& b) const {
        if (a.weight != b.weight) return a.weight > b.weight;
        return a.ch > b.ch;
    }
};

class Huffman {
public:
    // 统计 A-Z（大小写统一为小写），只保留频数大于零的字母
    void build_from_corpus(const std::string& corpus) {
        long long freq[26] = {0};
        for (char c : corpus) {
            if (c >= 'a' && c <= 'z') ++freq[c - 'a'];
            else if (c >= 'A' && c <= 'Z') ++freq[c - 'A'];
        }
        build_from_frequencies(freq);
    }

    void build_from_frequencies(const long long freq[26]) {
        clear();
        for (int i = 0; i < 26; ++i) m_freq[i] = freq[i];

        mystl::binary_heap<Entry, EntryCompare> pq;
        for (int i = 0; i < 26; ++i) {
            if (m_freq[i] == 0) continue;
            auto* t = new mystl::binary_tree<TreeNode>(TreeNode{m_freq[i], 'a' + i});
            pq.push(Entry{m_freq[i], 'a' + i, t});
        }

        if (pq.empty()) return;  // 空语料

        // 每轮取权重最小的两棵树合并后重新入队
        while (pq.size() > 1) {
            Entry a = pq.top();
            pq.pop();
            Entry b = pq.top();
            pq.pop();
            long long w = a.weight + b.weight;

            mystl::binary_tree<TreeNode> merged;
            mystl::binary_tree<TreeNode> ta = std::move(*a.tree);
            mystl::binary_tree<TreeNode> tb = std::move(*b.tree);
            merged = mystl::binary_tree<TreeNode>::join(TreeNode{w, -1}, std::move(ta), std::move(tb));
            delete a.tree;
            delete b.tree;

            auto* root = new mystl::binary_tree<TreeNode>(std::move(merged));
            pq.push(Entry{w, -1, root});
        }

        m_tree = std::move(*pq.top().tree);
        delete pq.top().tree;
        m_compare_count = pq.comparison_count();
        assign_codes();
    }

    bool empty() const { return m_tree.empty(); }

    long long total_letters() const {
        long long s = 0;
        for (int i = 0; i < 26; ++i) s += m_freq[i];
        return s;
    }

    long long frequency(int idx) const { return m_freq[idx]; }

    // 有效载荷位数 = Σ 频数 × 码长（用于与参考值比对）
    long long payload_bits() const {
        long long s = 0;
        for (int i = 0; i < 26; ++i) {
            if (m_freq[i] > 0) s += m_freq[i] * static_cast<long long>(m_code[i].size());
        }
        return s;
    }

    std::size_t leaf_count() const {
        std::size_t n = 0;
        for (int i = 0; i < 26; ++i)
            if (m_freq[i] > 0) ++n;
        return n;
    }

    std::size_t heap_comparisons() const { return m_compare_count; }

    const std::string& code(int idx) const { return m_code[idx]; }

    // 只保留 A-Z 并转小写，作为待编码文本
    static std::string filter_letters(const std::string& text) {
        std::string out;
        out.reserve(text.size());
        for (char c : text) {
            if (c >= 'a' && c <= 'z')
                out.push_back(c);
            else if (c >= 'A' && c <= 'Z')
                out.push_back(static_cast<char>(c - 'A' + 'a'));
        }
        return out;
    }

    // 编码：返回 false 表示文本含码表未收录的字母，missing 给出该字母
    bool encode(const std::string& filtered, mystl::bitmap& bits, char& missing) const {
        bits.clear();
        for (char c : filtered) {
            int idx = c - 'a';
            if (m_freq[idx] == 0) {
                missing = c;
                return false;
            }
            const std::string& cd = m_code[idx];
            for (char b : cd) bits.push(b == '1');
        }
        return true;
    }

    // 解码：只处理前 valid_bits 位
    bool decode(const mystl::bitmap& bits, std::size_t valid_bits, std::string& out) const {
        out.clear();
        if (m_tree.empty()) return false;

        // 单字母码表：该字母编码为 0，每个有效位对应一个字符
        if (leaf_count() == 1) {
            int only = -1;
            for (int i = 0; i < 26; ++i)
                if (m_freq[i]) only = i;
            out.assign(valid_bits, static_cast<char>('a' + only));
            return true;
        }

        const auto* node = m_tree.root();
        for (std::size_t i = 0; i < valid_bits; ++i) {
            node = bits.test(i) ? node->right : node->left;
            if (!node) return false;  // 非法位串
            if (!node->left && !node->right) {
                out.push_back(static_cast<char>(node->value.ch));
                node = m_tree.root();
            }
        }
        // 未走完整码字说明位串被截断
        return node == m_tree.root();
    }

    void print_code_table() const {
        std::printf("码表(字母 频数 码字):\n");
        for (int i = 0; i < 26; ++i) {
            if (m_freq[i] == 0) continue;
            std::printf("%c %lld %s\n", static_cast<char>('a' + i), m_freq[i], m_code[i].c_str());
        }
    }

    void print_frequencies() const {
        std::printf("字母频数: ");
        bool first = true;
        for (int i = 0; i < 26; ++i) {
            if (m_freq[i] == 0) continue;
            std::printf("%s%c=%lld", first ? "" : " ", static_cast<char>('a' + i), m_freq[i]);
            first = false;
        }
        std::printf("\n");
    }

    std::size_t tree_height() const { return m_tree.height(); }
    std::size_t tree_nodes() const { return m_tree.node_count(); }

private:
    void clear() {
        for (int i = 0; i < 26; ++i) {
            m_freq[i] = 0;
            m_code[i].clear();
        }
        m_tree.clear();
        m_compare_count = 0;
    }

    // 遍历树生成码表：左 0 右 1
    void assign_codes() {
        for (int i = 0; i < 26; ++i) m_code[i].clear();
        if (m_tree.empty()) return;

        if (leaf_count() == 1) {
            for (int i = 0; i < 26; ++i) {
                if (m_freq[i]) {
                    m_code[i] = "0";  // 单字母约定编码为 0
                    return;
                }
            }
        }
        std::string path;
        walk(m_tree.root(), path);
    }

    void walk(const mystl::binary_tree<TreeNode>::node* n, std::string& path) {
        if (!n) return;
        if (!n->left && !n->right) {
            int idx = n->value.ch - 'a';
            m_code[idx] = path.empty() ? "0" : path;
            return;
        }
        if (n->left) {
            path.push_back('0');
            walk(n->left, path);
            path.pop_back();
        }
        if (n->right) {
            path.push_back('1');
            walk(n->right, path);
            path.pop_back();
        }
    }

    long long m_freq[26] = {0};
    std::string m_code[26];
    mystl::binary_tree<TreeNode> m_tree;
    std::size_t m_compare_count = 0;
};

bool read_file(const std::string& path, std::string& out) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    out.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    return true;
}

bool file_exists(const std::string& p) {
    std::ifstream f(p);
    return f.good();
}

std::string resolve(const std::string& explicit_path, const char* rel, const char* fallback) {
    if (!explicit_path.empty()) return explicit_path;
    if (file_exists(rel)) return rel;
    if (file_exists(fallback)) return fallback;
    return rel;
}

// 读 avalon_frequencies.txt：每行"小写字母 频数"
bool load_frequency_table(const std::string& path, long long freq[26]) {
    std::ifstream f(path);
    if (!f) return false;
    for (int i = 0; i < 26; ++i) freq[i] = 0;
    std::string line;
    while (std::getline(f, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
        if (line.empty()) continue;
        std::istringstream iss(line);
        std::string letter;
        long long v = 0;
        if (iss >> letter >> v) {
            if (letter.size() == 1) {
                char c = letter[0];
                if (c >= 'a' && c <= 'z') freq[c - 'a'] = v;
            }
        }
    }
    return true;
}

// 完整演示一组"语料 -> 建树 -> 编码 -> 解码"
void run_case(const char* title, const Huffman& h, const std::string& text) {
    std::printf("----------- %s -----------\n", title);
    if (h.empty()) {
        std::printf("空语料：没有可编码的字母\n\n");
        return;
    }
    h.print_frequencies();
    h.print_code_table();
    std::printf("树高: %zu，结点数: %zu\n", h.tree_height(), h.tree_nodes());

    std::string filtered = Huffman::filter_letters(text);
    mystl::bitmap bits;
    char missing = 0;
    if (!h.encode(filtered, bits, missing)) {
        std::printf("错误：字母 '%c' 不在码表中\n\n", missing);
        return;
    }
    std::size_t valid = bits.size();
    std::size_t padded = (valid + 7) / 8 * 8;
    bits.resize(padded, false);

    std::printf("待编码文本(过滤后): %s\n", filtered.c_str());
    std::printf("编码位串: %s\n", bits.to_string(valid).c_str());
    std::printf("有效位数: %zu（补零到 %zu 位 = %zu 字节）\n", valid, padded, padded / 8);

    std::string decoded;
    if (!h.decode(bits, valid, decoded)) {
        std::printf("解码失败：位串非法或被截断\n\n");
        return;
    }
    std::printf("解码文本: %s\n", decoded.c_str());
    std::printf("解码与原文一致: %s\n\n", decoded == filtered ? "是" : "否");
}

}  // namespace

int main(int argc, char** argv) {
    enable_utf8_console();

    std::string corpus_path, text_path;
    if (argc >= 2) corpus_path = argv[1];
    if (argc >= 3) text_path = argv[2];

    // 1) aaabbc：语料与待编码文本同一份
    {
        std::string p = resolve(corpus_path, "exp/exp2/data/tiny_aaabbc.txt", "data/tiny_aaabbc.txt");
        std::string corpus;
        if (!read_file(p, corpus)) {
            std::printf("无法读取 %s\n", p.c_str());
            return 1;
        }
        Huffman h;
        h.build_from_corpus(corpus);
        run_case("样例 1：语料 aaabbc，编码 aaabbc", h, corpus);
    }

    // 2) 练习语料：统计频数后编码自身
    {
        std::string p = corpus_path.empty()
                            ? std::string("exp/exp2/data/training_letters.txt")
                            : corpus_path;
        std::string corpus;
        if (read_file(p, corpus)) {
            Huffman h;
            h.build_from_corpus(corpus);
            run_case("样例 2：练习语料 training_letters.txt", h, corpus);
        } else {
            std::printf("提示：未找到 %s，跳过样例 2\n\n", p.c_str());
        }
    }

    // 3) 演讲参考频数建码表，编码 Dream!
    {
        std::string p = corpus_path.empty() ? std::string("exp/exp2/data/avalon_frequencies.txt")
                                            : std::string("exp/exp2/data/avalon_frequencies.txt");
        long long freq[26];
        if (load_frequency_table(p, freq)) {
            Huffman h;
            h.build_from_frequencies(freq);
            std::printf("----------- 样例 3：《I Have a Dream》Avalon 参考频数 -----------\n");
            std::printf("参考频数总计: %lld 个字母\n", h.total_letters());
            std::printf("全文编码有效载荷: %lld 位\n", h.payload_bits());
            std::printf("建树优先级队列比较次数: %zu\n", h.heap_comparisons());
            h.print_code_table();
            std::printf("树高: %zu\n\n", h.tree_height());
            run_case("样例 3b：用演讲码表编码 Dream!（大小写与标点被过滤）", h, "Dream!");
        }
    }

    // 4) 单字母语料 aaaa，编码 aa
    {
        Huffman h;
        h.build_from_corpus("aaaa");
        run_case("样例 4：单字母语料 aaaa，编码 aa", h, "aa");
    }

    // 5) 空语料
    {
        Huffman h;
        h.build_from_corpus("");
        run_case("样例 5：空语料", h, "");
    }

    // 6) 码表未收录的字母
    {
        Huffman h;
        h.build_from_corpus("aaabbc");
        run_case("样例 6：待编码文本含码表未收录字母 z", h, "abcabz");
    }

    return 0;
}
