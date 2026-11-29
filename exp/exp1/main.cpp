// exp/exp1/main.cpp -- 表达式计算器
// 两个自编栈（操作数栈 + 运算符栈）求解中缀表达式，区分优先级、同级结合性与表达式合法性。
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>

#include "../../mystl/stack.hpp"
#include "../../mystl/vector.hpp"

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

// 控制台按 UTF-8 输出中文提示
void enable_utf8_console() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

// 表达式错误，携带可直接打印的中文提示
struct ExprError {
    std::string message;
    explicit ExprError(std::string m) : message(std::move(m)) {}
};

// 数值输出：整数不带小数点，其余用最短可读形式
std::string format_number(double v) {
    if (!std::isfinite(v)) return "非法结果";
    double rounded = std::floor(v + 0.5);
    if (std::fabs(v - rounded) < 1e-9 && std::fabs(v) < 1e15) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "%lld", static_cast<long long>(rounded));
        return buf;
    }
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.10g", v);
    return buf;
}

bool is_digit(char c) { return c >= '0' && c <= '9'; }

int precedence(char op) {
    if (op == '*' || op == '/') return 2;
    if (op == '+' || op == '-') return 1;
    return 0;  // '(' 优先级最低，不参与归约
}

class Calculator {
public:
    explicit Calculator(bool trace) : m_trace(trace) {}

    // 成功返回结果；失败抛出 ExprError
    double evaluate(const std::string& line) {
        reset();
        std::size_t i = 0;
        bool expect_operand = true;  // 当前是否应当读到一个"操作数"

        while (i < line.size()) {
            char c = line[i];

            if (c == ' ' || c == '\t') {
                ++i;
                continue;
            }

            if (is_digit(c) || (c == '.' && i + 1 < line.size() && is_digit(line[i + 1]))) {
                if (!expect_operand) throw ExprError("缺运算符");
                double value = read_number(line, i);
                m_nums.push(value);
                if (m_trace) trace("读入数值 " + format_number(value));
                expect_operand = false;
                continue;
            }

            if (c == '(') {
                if (!expect_operand) throw ExprError("缺运算符");
                m_ops.push(c);
                if (m_trace) trace(std::string("读入左括号 ("));
                expect_operand = true;
                ++i;
                continue;
            }

            if (c == ')') {
                if (expect_operand) throw ExprError("缺操作数");
                // 归约到匹配的左括号
                while (!m_ops.empty() && m_ops.top() != '(') {
                    reduce_once();
                }
                if (m_ops.empty()) throw ExprError("括号不匹配");
                m_ops.pop();
                if (m_trace) trace("匹配右括号 )，弹出左括号");
                expect_operand = false;
                ++i;
                continue;
            }

            if (c == '+' || c == '-' || c == '*' || c == '/') {
                bool unary = false;
                if (expect_operand) {
                    // 一元正负号：补一个 0 作为左操作数，转成二元运算
                    if (c == '+' || c == '-') {
                        m_nums.push(0.0);
                        unary = true;
                        if (m_trace) trace(std::string("识别一元符号 ") + c + "，补零");
                    } else {
                        throw ExprError("缺操作数");
                    }
                }
                // 一元符号不参与归约，直接压栈，使 -(3+4) 绑定到括号
                if (!unary) {
                    // 同级运算符从左向右结合：top 优先级 >= 当前优先级即归约
                    while (!m_ops.empty() && m_ops.top() != '(' &&
                           precedence(m_ops.top()) >= precedence(c)) {
                        reduce_once();
                    }
                }
                m_ops.push(c);
                if (m_trace) trace(std::string("运算符入栈 ") + c);
                expect_operand = true;
                ++i;
                continue;
            }

            throw ExprError(std::string("非法字符 '") + c + "'");
        }

        if (expect_operand) throw ExprError("缺操作数");

        while (!m_ops.empty()) {
            if (m_ops.top() == '(') throw ExprError("括号不匹配");
            reduce_once();
        }
        if (m_nums.size() != 1) throw ExprError("表达式不完整");
        double result = m_nums.top();
        m_nums.pop();
        return result;
    }

private:
    void reset() {
        m_nums.clear();
        m_ops.clear();
    }

    static double read_number(const std::string& line, std::size_t& i) {
        std::size_t start = i;
        bool dot = false;
        while (i < line.size()) {
            char c = line[i];
            if (is_digit(c)) {
                ++i;
            } else if (c == '.' && !dot) {
                dot = true;
                ++i;
            } else {
                break;
            }
        }
        // 用标准库把数字片段转成 double（仅做词法转换）
        std::string token = line.substr(start, i - start);
        char* end = nullptr;
        double v = std::strtod(token.c_str(), &end);
        if (end == token.c_str() || *end != '\0') throw ExprError("非法数字");
        return v;
    }

    void reduce_once() {
        if (m_ops.empty()) throw ExprError("缺操作数");
        char op = m_ops.top();
        m_ops.pop();
        if (m_nums.size() < 2) throw ExprError("缺操作数");
        double rhs = m_nums.top();
        m_nums.pop();
        double lhs = m_nums.top();
        m_nums.pop();

        double r = 0.0;
        switch (op) {
            case '+':
                r = lhs + rhs;
                break;
            case '-':
                r = lhs - rhs;
                break;
            case '*':
                r = lhs * rhs;
                break;
            case '/':
                if (std::fabs(rhs) < 1e-12) throw ExprError("除零错误");
                r = lhs / rhs;
                break;
            default:
                throw ExprError("非法运算符");
        }
        m_nums.push(r);
        if (m_trace) {
            trace(std::string("归约 ") + format_number(lhs) + " " + op + " " + format_number(rhs) +
                  " = " + format_number(r));
        }
    }

    void trace(const std::string& what) const {
        std::printf("    [栈] %s | 操作数栈(底->顶): ", what.c_str());
        const auto& data = m_nums.container();
        for (std::size_t k = 0; k < data.size(); ++k) {
            std::printf("%s%s", k ? "," : "", format_number(data[k]).c_str());
        }
        std::printf(" | 运算符栈(底->顶): ");
        const auto& ops = m_ops.container();
        for (std::size_t k = 0; k < ops.size(); ++k) std::printf("%c", ops[k]);
        std::printf("\n");
    }

    bool m_trace = false;
    mystl::stack<double> m_nums;
    mystl::stack<char> m_ops;
};

// 依次解析命令行参数：--trace 开启栈变化，第一个非选项参数为文件路径
bool parse_args(int argc, char** argv, std::string& path, bool& trace) {
    trace = false;
    path.clear();
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--trace" || a == "-v") {
            trace = true;
        } else {
            path = a;
        }
    }
    return true;
}

bool file_exists(const std::string& p) {
    std::ifstream f(p);
    return f.good();
}

std::string resolve_data_path(const std::string& explicit_path) {
    if (!explicit_path.empty()) return explicit_path;
    const char* candidates[] = {
        "exp/exp1/data/expressions.txt",
        "../exp/exp1/data/expressions.txt",
        "data/expressions.txt",
        "../../exp/exp1/data/expressions.txt",
    };
    for (const char* c : candidates) {
        if (file_exists(c)) return c;
    }
    return "exp/exp1/data/expressions.txt";
}

}  // namespace

int main(int argc, char** argv) {
    enable_utf8_console();
    std::string path;
    bool trace = false;
    parse_args(argc, argv, path, trace);

    Calculator calc(trace);
    path = resolve_data_path(path);

    // 没有可读文件时进入交互模式：逐行从标准输入读取，单条出错后仍继续
    std::ifstream fin;
    if (file_exists(path)) {
        fin.open(path);
    }

    std::string line;
    std::size_t index = 0;
    bool interactive = !fin.is_open();
    if (interactive) {
        std::printf("未找到数据文件 %s，进入交互模式（每行一条表达式，Ctrl+Z 回车结束）\n",
                    path.c_str());
    } else {
        std::printf("数据文件: %s\n", path.c_str());
        std::printf("序号\t表达式\t\t\t结果/错误\n");
    }

    while (true) {
        if (interactive) {
            std::printf("表达式> ");
            std::fflush(stdout);
            if (!std::getline(std::cin, line)) break;
            if (line.empty()) continue;
        } else {
            if (!std::getline(fin, line)) break;
            ++index;
            // 去掉 Windows 换行残留
            while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
            if (line.empty()) continue;
        }

        std::string shown = line;
        if (trace) std::printf("\n--- 第 %zu 条: %s ---\n", index, line.c_str());
        try {
            double v = calc.evaluate(line);
            if (interactive) {
                std::printf("= %s\n", format_number(v).c_str());
            } else {
                std::printf("%zu\t%s\t\t\t%s\n", index, shown.c_str(), format_number(v).c_str());
            }
        } catch (const ExprError& e) {
            if (interactive) {
                std::printf("错误: %s\n", e.message.c_str());
            } else {
                std::printf("%zu\t%s\t\t\t%s\n", index, shown.c_str(), e.message.c_str());
            }
        }
    }

    return 0;
}
