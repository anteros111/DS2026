# DS2026 算法与数据结构课程实验

四个应用全部用 C++17 实现，核心容器与算法均来自本仓库自编的 `mystl/`，标准库只用于字符串、
文件读写、计时和结果核对。

## 环境与构建

| 项目 | 说明 |
| --- | --- |
| 编译器 | MSVC 19.51（Visual Studio 2022），`/std:c++17` |
| 备选编译器 | g++ / clang++，`-std=c++17 -O2` 即可（源码只用标准 C++17，Windows 专有代码已用 `_WIN32` 保护） |
| 构建脚本 | `tools\build.bat [exp1\|exp2\|exp3\|exp4\|selftest\|all]` |
| 编译器探测 | 脚本自动按顺序找：PATH 上的 `cl` → `vswhere` 定位的 Visual Studio → 常见安装路径 → PATH 上的 `g++`；都找不到时给出安装提示并以退出码 2 结束 |

```bat
cd DS2026
tools\build.bat all          :: 编译四个实验入口与 mystl 自检
```

构建产物统一放在 `build\`（不入库）。所有命令都在**仓库根目录**执行，数据路径按相对路径解析，
也可以在命令行显式传入数据文件路径。

## 四个演示入口

| 实验 | 入口 | 数据路径 | 演示内容 |
| --- | --- | --- | --- |
| exp1 表达式计算器 | `build\exp1.exe` | `exp\exp1\data\expressions.txt` | 双栈求值，优先级/结合性/五类错误；`--trace` 打印每次入栈与归约的栈状态 |
| exp2 Huffman 编解码 | `build\exp2.exe` | `exp\exp2\data\tiny_aaabbc.txt`、`training_letters.txt`、`avalon_frequencies.txt` | 建树、码表、位图编码、解码回验；含单字母、空语料、未收录字母 |
| exp3 校园导航 | `build\exp3.exe` | `exp\exp3\data\campus_map.txt`、`campus_map_unreachable.txt` | BFS 最少路段、Dijkstra 最短距离、经停、封路/恢复、不可达 |
| exp4 记录排序 | `build\exp4.exe` | `exp\exp4\data\readings_demo.txt`、`benchmark\` | 希尔每趟结果、九份基准计时、插入对比、分位数统计与参考值核对 |

补充用法：

```bat
build\exp1.exe --trace                             :: 打印栈变化过程
build\exp2.exe exp\exp2\data\tiny_aaabbc.txt       :: 指定语料文件
build\exp3.exe --stdin                             :: 交互模式：bfs/distance/close/open
build\exp4.exe --demo-only                         :: 只跑小样例，不跑百万级基准
build\exp4.exe <输入文件> [输出文件]                :: 单文件排序并导出、统计
build\selftest.exe                                 :: mystl 自检（17 项）
```

## mystl 自检入口（验证入口）

除四个应用之外，`mystl/selftest.cpp` 是自编库的独立验证程序，**不依赖任何实验数据**：

```bat
tools\build.bat selftest     :: 只编译自检程序
build\selftest.exe           :: 运行，逐项打印 PASS/FAIL 与合计，有失败时退出码为 1
```

当前结果：**17 项全部通过**。它覆盖 `mystl/` 下全部 16 个头文件，做法是拿标准库容器当对照：

| 被验证对象 | 对照标准 | 检查内容 |
| --- | --- | --- |
| vector / list / stack / queue / bitmap | 手工期望值 | 序列顺序、容量、按位读写 |
| binary_heap、leftist_heap | `std::priority_queue` | 2000 次随机入堆后逐项弹出，顺序必须完全一致 |
| bst、avl_tree、splay_tree、skip_list | `std::set` | 随机 4000 步增删查，返回布尔值与 size 逐步比对，中序序列与 `std::set` 一致 |
| red_black_tree | `std::set` + 性质校验 | 增删 4000 步后校验根为黑、红结点无红孩子、各分支黑高一致 |
| btree | `std::set` + 结构校验 | 关键字有序、子结点数匹配、叶层深度一致、中序序列一致 |
| hash_table | `std::set` | 增删查与装载因子（超过 1 自动再散列） |
| sort.hpp 五种排序 | `std::sort` | 20 组随机数据的结果逐项比对 |

## mystl 自编结构清单

| 分类 | 结构 | 头文件 | 主要使用者 |
| --- | --- | --- | --- |
| 顺序/链接容器 | 向量 | `vector.hpp` | exp4 排序、各容器底座 |
| | 列表 | `list.hpp` | 自检 |
| 适配器 | 栈 | `stack.hpp` | exp1 操作数栈/运算符栈 |
| | 队列 | `queue.hpp` | exp3 BFS |
| 位结构 | 位图 | `bitmap.hpp` | exp2 位串与有效长度、exp4 编号校验 |
| 树 | 二叉树 | `binary_tree.hpp` | exp2 Huffman 树 |
| | 二叉搜索树 BST | `bst.hpp` | 自检（对照基线） |
| | AVL 树 | `avl.hpp` | 自检 |
| | 伸展树 | `splay_tree.hpp` | 自检 |
| | 红黑树 | `red_black_tree.hpp` | 自检（含增删与性质校验） |
| | B 树 | `btree.hpp` | 自检（结构关系与中序校验） |
| 图 | 邻接矩阵图 | `graph.hpp` | exp3 建图、封路 |
| 字典 | 散列表（链地址法） | `hash_table.hpp` | 自检 |
| | 跳表 | `skip_list.hpp` | 自检 |
| 优先级队列 | 完全二叉堆 | `binary_heap.hpp` | exp2 建树 |
| | 左式堆 | `leftist_heap.hpp` | 自检 |
| 排序 | 插入/希尔/快速/归并/堆 | `sort.hpp` | exp4 |

自检用标准库容器作为对照：随机增删查 4000 步逐步比对，AVL 与红黑树另外校验平衡性质，
B 树校验关键字区间与叶层深度，五种排序与 `std::sort` 的结果逐项比较。

## 实测结果摘要

| 实验 | 任务书参考值 | 本实现 |
| --- | --- | --- |
| exp1 | `2+3*(4-1)=11`、`8/4/2=1`、`10.5+0.5=11`、`2*-(3+4)=-14` | 全部一致，错误分类一致 |
| exp2 | aaabbc 编码 9 位；Avalon 频数 6801、有效载荷 28550 位 | 9 位；6801；28550 位，逐项一致 |
| exp3 | BFS 2 段 440 米；Dijkstra 3 段 310 米；经停 02 共 5 段 385 米 | 完全一致，封路后 440 米，恢复后 310 米 |
| exp4 | 1 万 41/115/157/1259/898；10 万 40/114/155/1321/8773；100 万 41/115/156/1332/88122 | 三档统计量全部一致 |

## 数据说明

- 仓库只保留演示小样本：`exp1/expressions.txt`、`exp2` 三份小语料与参考频数、`exp3` 两份地图、
  `exp4/readings_demo.txt` 与 `expected_summary.txt`。
- 大规模基准（`exp4/data/benchmark/`，共 40 MB）与外部排序数据（`exp4/data/external/`，142 MB）
  按数据包说明在本地放置，**不纳入版本库**。
- 运行输出、排序导出清单与临时分段写在 `exp/exp4/out/`，同样不入库（见 `.gitignore`）。

## 提交约定

只提交 `.cpp`、`.h`、`.hpp` 源码、`README.md` 与四份 `report.pdf`。IDE 工程目录
（`.sln`、`.vcxproj`、`.vs/`）、构建产物（`*.obj`、`*.exe`、`*.pdb` 等）与生成目录
（`build/`、`Debug/`、`Release/`、`out/`）都已写入 `.gitignore`。

`tools/` 下除 `build.bat` 外的脚本只用于生成报告（`make_reports.py` 按教师模板排版、
`reports_content.py` 是报告正文），它们不参与程序的编译与运行。
