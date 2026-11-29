// exp/exp3/main.cpp -- 中国计量大学校园导航
// 自编邻接矩阵建图，自编队列做 BFS 查最少路段，Dijkstra 查最短距离，支持经停、封路与恢复。
#include <climits>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "../../mystl/graph.hpp"
#include "../../mystl/queue.hpp"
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

const int INF = INT_MAX / 4;

struct Place {
    std::string id;    // 保留前导零，例如 "01"
    std::string name;  // 名称无空格
};

class CampusMap {
public:
    bool load(const std::string& path, std::string& err) {
        std::ifstream f(path);
        if (!f) {
            err = "无法打开地图文件 " + path;
            return false;
        }
        m_places.clear();
        m_file = path;

        std::string line;
        if (!std::getline(f, line)) {
            err = "地图文件为空";
            return false;
        }
        trim(line);
        std::istringstream head(line);
        long long n = 0, m = 0;
        if (!(head >> n >> m) || n <= 0 || m < 0) {
            err = "首行应为：地点数 道路数";
            return false;
        }

        m_places.reserve(static_cast<std::size_t>(n));
        for (long long i = 0; i < n; ++i) {
            if (!std::getline(f, line)) {
                err = "地点记录不足 n 行";
                return false;
            }
            trim(line);
            if (line.empty()) {
                --i;
                continue;
            }
            std::istringstream iss(line);
            Place p;
            if (!(iss >> p.id >> p.name)) {
                err = "地点记录格式应为：编号 名称，出错行：" + line;
                return false;
            }
            m_places.push_back(p);
        }

        m_g.reset(m_places.size());
        m_road_count = 0;
        for (long long i = 0; i < m; ++i) {
            if (!std::getline(f, line)) {
                err = "道路记录不足 m 行";
                return false;
            }
            trim(line);
            if (line.empty()) {
                --i;
                continue;
            }
            std::istringstream iss(line);
            std::string a, b;
            long long d = 0;
            if (!(iss >> a >> b >> d) || d <= 0) {
                err = "道路记录格式应为：端点 端点 距离，出错行：" + line;
                return false;
            }
            int u = find(a), v = find(b);
            if (u < 0 || v < 0) {
                err = "道路记录引用了未定义的地点：" + line;
                return false;
            }
            m_g.add_undirected_edge(static_cast<std::size_t>(u), static_cast<std::size_t>(v),
                                    static_cast<int>(d));
            ++m_road_count;
        }
        return true;
    }

    bool loaded() const { return !m_places.empty(); }
    const std::string& file() const { return m_file; }
    std::size_t place_count() const { return m_places.size(); }
    std::size_t road_count() const { return m_road_count; }
    std::size_t matrix_bytes() const { return m_g.storage_bytes(); }

    int find(const std::string& id) const {
        for (std::size_t i = 0; i < m_places.size(); ++i) {
            if (m_places[i].id == id) return static_cast<int>(i);
        }
        return -1;
    }

    const Place& place(std::size_t i) const { return m_places[i]; }

    // 关闭 / 恢复一条双向道路，返回 false 表示该道路本来就不存在
    bool close_road(int u, int v) {
        if (!m_g.has_edge(u, v)) return false;
        m_g.remove_undirected_edge(u, v);
        return true;
    }

    void open_road(int u, int v, int dist) { m_g.add_undirected_edge(u, v, dist); }

    // BFS：最少路段。返回段数，路径写入 path；不可达返回 -1
    int bfs(int s, int t, mystl::vector<int>& path) const {
        std::size_t n = m_places.size();
        mystl::vector<int> dist(n, -1);
        mystl::vector<int> prev(n, -1);
        mystl::vector<char> visited(n, 0);
        mystl::queue<int> q;

        dist[s] = 0;
        visited[s] = 1;
        q.push(s);
        while (!q.empty()) {
            int u = q.front();
            q.pop();
            for (std::size_t v = 0; v < n; ++v) {
                if (visited[v] || !m_g.has_edge(u, v)) continue;
                visited[v] = 1;
                dist[v] = dist[u] + 1;
                prev[v] = u;
                q.push(static_cast<int>(v));
            }
        }
        if (dist[t] < 0) return -1;
        build_path(prev, s, t, path);
        return dist[t];
    }

    // Dijkstra：最短距离。返回距离和下标的段数；不可达返回 -1
    int dijkstra(int s, int t, mystl::vector<int>& path, int& total_dist) const {
        std::size_t n = m_places.size();
        mystl::vector<int> dist(n, INF);
        mystl::vector<int> prev(n, -1);
        mystl::vector<char> visited(n, 0);

        dist[s] = 0;
        for (std::size_t round = 0; round < n; ++round) {
            int u = -1;
            int best = INF;
            for (std::size_t i = 0; i < n; ++i) {
                if (!visited[i] && dist[i] < best) {
                    best = dist[i];
                    u = static_cast<int>(i);
                }
            }
            if (u < 0) break;
            visited[u] = 1;
            for (std::size_t v = 0; v < n; ++v) {
                if (visited[v] || !m_g.has_edge(u, v)) continue;
                long long nd = static_cast<long long>(dist[u]) + m_g.weight(u, v);
                if (nd < dist[v]) {
                    dist[v] = static_cast<int>(nd);
                    prev[v] = u;
                }
            }
        }
        if (dist[t] >= INF) return -1;
        build_path(prev, s, t, path);
        total_dist = dist[t];
        return static_cast<int>(path.size()) - 1;
    }

    // 两点之间的路段距离（相邻时有效），用于路径总距离求和
    int edge_distance(int u, int v) const { return m_g.weight(u, v); }

    void print_path(const mystl::vector<int>& path, int total_dist) const {
        for (std::size_t i = 0; i < path.size(); ++i) {
            if (i) std::printf(" → ");
            std::printf("%s %s", m_places[path[i]].id.c_str(), m_places[path[i]].name.c_str());
        }
        std::printf("，%zu 段、%d 米\n", path.size() - 1, total_dist);
    }

private:
    static void trim(std::string& s) {
        while (!s.empty() && (s.back() == '\r' || s.back() == '\n' || s.back() == ' ')) s.pop_back();
        std::size_t b = 0;
        while (b < s.size() && (s[b] == ' ' || s[b] == '\t')) ++b;
        if (b) s.erase(0, b);
    }

    static void build_path(const mystl::vector<int>& prev, int s, int t, mystl::vector<int>& path) {
        path.clear();
        int cur = t;
        while (cur != -1) {
            path.push_back(cur);
            if (cur == s) break;
            cur = prev[cur];
        }
        // 反转
        for (std::size_t i = 0, j = path.size(); i + 1 < j; ++i, --j) {
            int tmp = path[i];
            path[i] = path[j - 1];
            path[j - 1] = tmp;
        }
    }

    mystl::vector<Place> m_places;
    mystl::graph<int> m_g;
    std::size_t m_road_count = 0;
    std::string m_file;
};

// ---------- 查询执行 ----------

enum class Mode { Bfs, Distance };

struct QueryResult {
    bool ok = false;
    std::string message;      // 出错时的提示
    mystl::vector<int> path;  // 完整地点序列
    int segments = 0;
    int total_dist = 0;
};

class Navigator {
public:
    explicit Navigator(const CampusMap& map) : m_map(map) {}

    QueryResult query(Mode mode, int s, int t) const {
        QueryResult r;
        if (s < 0 || t < 0) {
            r.message = "错误：无效地点编号";
            return r;
        }
        if (s == t) {
            r.ok = true;
            r.path.push_back(s);
            r.segments = 0;
            r.total_dist = 0;
            return r;
        }
        if (mode == Mode::Bfs) {
            int segs = m_map.bfs(s, t, r.path);
            if (segs < 0) {
                r.message = "错误：终点不可达";
                return r;
            }
            r.ok = true;
            r.segments = segs;
            r.total_dist = sum_distance(r.path);
        } else {
            int d = 0;
            int segs = m_map.dijkstra(s, t, r.path, d);
            if (segs < 0) {
                r.message = "错误：终点不可达";
                return r;
            }
            r.ok = true;
            r.segments = segs;
            r.total_dist = d;
        }
        return r;
    }

    // 带经停点：两段路线相接，经停点只出现一次
    QueryResult query_via(Mode mode, int s, int w, int t) const {
        QueryResult r;
        if (s < 0 || w < 0 || t < 0) {
            r.message = "错误：无效地点编号";
            return r;
        }
        QueryResult a = query(mode, s, w);
        if (!a.ok) {
            r.message = a.message;
            return r;
        }
        if (w == t) {
            r = a;
            return r;
        }
        QueryResult b = query(mode, w, t);
        if (!b.ok) {
            r.message = b.message;
            return r;
        }
        r.ok = true;
        r.path = a.path;
        for (std::size_t i = 1; i < b.path.size(); ++i) r.path.push_back(b.path[i]);
        r.segments = static_cast<int>(r.path.size()) - 1;
        r.total_dist = mode == Mode::Distance ? a.total_dist + b.total_dist : sum_distance(r.path);
        return r;
    }

    int sum_distance(const mystl::vector<int>& path) const {
        int sum = 0;
        for (std::size_t i = 0; i + 1 < path.size(); ++i) {
            sum += m_map.edge_distance(path[i], path[i + 1]);
        }
        return sum;
    }

private:
    const CampusMap& m_map;
};

std::string resolve_map(const std::string& explicit_path) {
    if (!explicit_path.empty()) return explicit_path;
    const char* cands[] = {"exp/exp3/data/campus_map.txt", "data/campus_map.txt",
                           "../exp/exp3/data/campus_map.txt"};
    for (const char* c : cands) {
        std::ifstream f(c);
        if (f.good()) return c;
    }
    return "exp/exp3/data/campus_map.txt";
}

// 由主地图路径推出不可达测试地图路径
std::string unreachable_path(const std::string& map_path) {
    std::string p = map_path;
    std::size_t pos = p.find_last_of("/\\");
    std::string dir = (pos == std::string::npos) ? std::string() : p.substr(0, pos + 1);
    return dir + "campus_map_unreachable.txt";
}

void print_header(const CampusMap& m) {
    std::printf("地图: %s\n", m.file().c_str());
    std::printf("地点数: %zu，道路数: %zu，邻接矩阵占用: %zu 字节\n", m.place_count(), m.road_count(),
                m.matrix_bytes());
}

void run_query(const CampusMap& map, const Navigator& nav, Mode mode, const std::string& s,
               const std::string& t, const std::string& via) {
    int si = map.find(s), ti = map.find(t);
    if (si < 0) {
        std::printf("错误：无效地点编号 %s\n", s.c_str());
        return;
    }
    if (ti < 0) {
        std::printf("错误：无效地点编号 %s\n", t.c_str());
        return;
    }
    QueryResult r;
    const char* label = mode == Mode::Bfs ? "BFS（最少路段）" : "Dijkstra（最短距离）";
    if (!via.empty()) {
        int vi = map.find(via);
        if (vi < 0) {
            std::printf("错误：无效地点编号 %s\n", via.c_str());
            return;
        }
        std::printf("[%s] %s → %s，经停 %s：", label, s.c_str(), t.c_str(), via.c_str());
        r = nav.query_via(mode, si, vi, ti);
    } else {
        std::printf("[%s] %s → %s：", label, s.c_str(), t.c_str());
        r = nav.query(mode, si, ti);
    }
    if (!r.ok) {
        if (r.message == "错误：终点不可达")
            std::printf("错误：%s 到 %s 不可达\n", s.c_str(), t.c_str());
        else
            std::printf("%s\n", r.message.c_str());
        return;
    }
    map.print_path(r.path, r.total_dist);
}

// 内置演示：覆盖任务书验收要求的全部场景
void run_demo(const std::string& map_path) {
    CampusMap map;
    std::string err;
    if (!map.load(resolve_map(map_path), err)) {
        std::printf("%s\n", err.c_str());
        return;
    }
    print_header(map);
    Navigator nav(map);

    std::printf("\n===== 演示 1：BFS 与 Dijkstra 对比 01 → 08 =====\n");
    run_query(map, nav, Mode::Bfs, "01", "08", "");
    run_query(map, nav, Mode::Distance, "01", "08", "");

    std::printf("\n===== 演示 2：经停 02 明德南楼 =====\n");
    run_query(map, nav, Mode::Distance, "01", "08", "02");

    std::printf("\n===== 演示 3：封闭 09—30 后查询，再恢复 =====\n");
    int u = map.find("09"), v = map.find("30");
    if (u >= 0 && v >= 0) {
        int w = map.edge_distance(u, v);
        if (map.close_road(u, v)) {
            std::printf("已封闭 09—30（原距离 %d 米）\n", w);
            run_query(map, nav, Mode::Distance, "01", "08", "");
            run_query(map, nav, Mode::Distance, "08", "01", "");  // 反向查询
            map.open_road(u, v, w);
            std::printf("已恢复 09—30\n");
            run_query(map, nav, Mode::Distance, "01", "08", "");
        }
    }

    std::printf("\n===== 演示 4：同点、无效编号 =====\n");
    run_query(map, nav, Mode::Distance, "02", "02", "");
    run_query(map, nav, Mode::Bfs, "02", "02", "");
    run_query(map, nav, Mode::Distance, "99", "01", "");
    run_query(map, nav, Mode::Bfs, "01", "99", "");

    std::printf("\n===== 演示 5：不可达测试地图 =====\n");
    CampusMap um;
    if (!um.load(unreachable_path(resolve_map(map_path)), err)) {
        std::printf("提示：未找到不可达测试地图（%s）\n", err.c_str());
        return;
    }
    print_header(um);
    Navigator unav(um);
    run_query(um, unav, Mode::Distance, "01", "15", "");
    run_query(um, unav, Mode::Bfs, "01", "15", "");
}

// 交互模式：逐行读命令
void run_interactive(const std::string& map_path) {
    CampusMap map;
    std::string err;
    if (!map.load(resolve_map(map_path), err)) {
        std::printf("%s\n", err.c_str());
        return;
    }
    print_header(map);
    Navigator nav(map);
    std::printf("命令：bfs 起点 终点 | distance 起点 终点 [经停] | close 端点 端点 | open 端点 端点 | quit\n");

    std::string line;
    while (true) {
        std::printf("> ");
        std::fflush(stdout);
        if (!std::getline(std::cin, line)) break;
        if (line.empty()) continue;
        std::istringstream iss(line);
        std::string cmd, a, b, c;
        if (!(iss >> cmd)) continue;
        if (cmd == "quit" || cmd == "exit") break;
        if (cmd == "bfs" || cmd == "distance") {
            if (!(iss >> a >> b)) {
                std::printf("用法：%s 起点 终点 [经停]\n", cmd.c_str());
                continue;
            }
            iss >> c;
            run_query(map, nav, cmd == "bfs" ? Mode::Bfs : Mode::Distance, a, b, c);
        } else if (cmd == "close" || cmd == "open") {
            if (!(iss >> a >> b)) {
                std::printf("用法：%s 端点 端点\n", cmd.c_str());
                continue;
            }
            int u = map.find(a), v = map.find(b);
            if (u < 0 || v < 0) {
                std::printf("错误：无效地点编号\n");
                continue;
            }
            if (cmd == "close") {
                if (map.close_road(u, v))
                    std::printf("已封闭 %s—%s\n", a.c_str(), b.c_str());
                else
                    std::printf("%s—%s 之间没有道路\n", a.c_str(), b.c_str());
            } else {
                if (map.close_road(u, v)) {
                    std::printf("提示：%s—%s 原本是通的，已恢复\n", a.c_str(), b.c_str());
                } else {
                    // 需要知道原距离：交互模式下重新读地图文件取值
                    CampusMap fresh;
                    std::string e;
                    int w = 0;
                    if (fresh.load(map.file(), e) && (int)map.find(a) >= 0) {
                        int fu = fresh.find(a), fv = fresh.find(b);
                        if (fu >= 0 && fv >= 0) w = fresh.edge_distance(fu, fv);
                    }
                    map.open_road(u, v, w);
                    std::printf("已恢复 %s—%s（%d 米）\n", a.c_str(), b.c_str(), w);
                }
            }
        } else {
            std::printf("未知命令：%s\n", cmd.c_str());
        }
    }
}

}  // namespace

int main(int argc, char** argv) {
    enable_utf8_console();

    std::string map_path;
    bool interactive = false;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--stdin" || a == "-i") {
            interactive = true;
        } else {
            map_path = a;
        }
    }

    if (interactive) {
        run_interactive(map_path);
    } else {
        run_demo(map_path);
    }
    return 0;
}
