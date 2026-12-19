# DagFlow Lab | 任务调度与依赖综合管理系统

C++17 / CMake · 自实现数据结构 · 离线运行 · 课程设计题目二十九

DagFlow Lab 将任务建模为有向图，在依赖约束下进行优先级调度、关键路径分析、并行资源模拟与策略比较。核心为 C++ 控制台程序；DagFlow Studio 是只读本地可视化工作台，直接展示C++导出的真实结果。独立于 NVWA、ROS、CUDA，无第三方运行时依赖，不接入在线服务。

**当前阶段：P6e 可试用候选版。** M1–M6、E1–E3、事务式图编辑、四策略、独立验证、性能基准、导出、可视化已实现。报告、演示视频与最终交付包装尚未制作。课程对学生独立完成、引用和辅助说明的要求不变；项目使用范围由教师/用户管理。

## 快速开始

Ubuntu/Linux 上已实测的一键试用：`bash scripts/try.sh`。它只在本仓库内构建、运行 CTest、生成真实示例数据和单文件 HTML，不安装软件或改动其他仓库。详情见 [试用验收指南](doc/trial_guide.md)。

Ubuntu/Linux、macOS或其他具有C++17编译器的环境，CMake ≥3.16。GCC/Clang 推荐。Windows需支持C++17的CMake编译环境，尚未在Windows实测。

```bash
git clone https://github.com/haotongyu38-commits/dagflow-lab.git
cd dagflow-lab
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/dagflow
```

菜单1读入 `data/normal/tasks.csv` 和 `data/normal/deps.csv`。也可直接 `./build/dagflow data/normal/tasks.csv data/normal/deps.csv`（批处理输出建图、拓扑和串行调度）。若为多配置编译器，需添加 `--config Debug`，执行文件可能位于 build/Debug。

## 可视化：三条命令

```bash
mkdir -p output
./build/dagflow --export data/normal/tasks.csv data/normal/deps.csv 2 Critical output/demo
# 普通浏览器打开 visualization/dashboard.html
```

目标目录不能已存在，重跑换一个新名称。在页面中一次选择 output/demo 的6个CSV；可另选 doc/benchmark_20261214.csv 查看性能基准。DAG分层、缩放、关键路径、节点详情、CPU甘特图、时间播放、搜索、策略推荐均来自导出数据。仅图输入选择 tasks.csv + deps.csv 即可。**可视化不重新调度**；改变处理器/策略应重新运行C++并导入新包。

## 自己制作/导入其他数据

UTF-8 `tasks.csv` 表头 `id,name,duration,priority`；`deps.csv` 表头 `from,to`，前驱→后继。编号唯一非空，时长整数1–20，优先级整数1–10（小值优先），同优先级按原始输入顺序。支持引号/逗号转义、BOM、LF/CRLF。数据只使用自行构造的抽象示意；不得接入在线服务、真实个人/地理数据、第三方数据源或涉密信息。正式测试数据至少15任务、20边、一个任务≥3前驱、2起点、1终点；另备环和错误格式数据。

可将两个新文件放在任意目录，菜单1输入完整路径；或直接 `./build/dagflow --export /path/tasks.csv /path/deps.csv 2 FIFO output/case2`。更多细节、表格转换、手算样例和异常诊断见 [自建数据导入指南](doc/data_import.md)。

## 功能与菜单验收

| 菜单 | 功能 | 题目对应 |
|---|---|---|
| 1/2 | 文件读入、邻接表与入度 | M1 |
| 3 | Kahn拓扑、环检测及具体环路径 | M2 |
| 4 | 手写有序线性表动态优先级调度 | M3 |
| 5/6 | 时序统计、工期、等待、峰值、手写归并排序 | M4/M5 |
| 7/8 | 前驱后继和执行区间查询 | M5 |
| 9 | 保存串行文本报告 | M4 |
| 10 | 小顶堆与线性表取最值计时 | E1 |
| 11 | 显式AOE网最早最晚时间、关键路径 | E2 |
| 12 | 1–8处理器离散事件模拟 | E3 |
| 13 | 任务与依赖事务式增删改 | 附加 |
| 14 | 四种策略独立验证、双目标推荐 | 创新 |
| 15/16 | 图保存、完整高级调度包 | 创新 |
| 17/0 | 保存并退出 / 直接退出 | M6 |

菜单为中英双语标题，底层操作提示仍以英文为主。M3保留有序表而不是用堆替换。菜单10单次pop计时含时钟开销，应通过基准工具多次采样获得更可靠的比较。各选做独立入口，可在相同示例图上验证。

## 架构与知识导航

```text
CSV -> TaskLoader -> TaskGraph (邻接表 + 自实现ID散列表)
                         |-> Kahn / DFS cycle
                         |-> OrderedList / MinHeap -> Scheduler
                         |-> AOE / Critical rank
                         |-> ResultValidator -> ExportBundle -> Studio
```

| 目录 | 职责 |
|---|---|
| src/model | UTF-8 与任务文本校验（最底层的模块） |
| src/structures | 邻接表、索引、循环队列、有序表、堆、图编辑 |
| src/algorithms | Kahn、DFS环、串行与多处理器调度、AOE、归并排序 |
| src/services | 策略评估、独立验证、随机生成与基准 |
| src/io | CSV解析、语义校验、导出 |
| data | 正常、边界、异常自建夹具 |
| test | 单元、集成、浏览器测试与预报告证据 |
| visualization | 本地 HTML/JS 工作台 |
| doc | 需求、设计、知识地图、基准、导出协议、导入指南 |

**源码结构**：每个模块目录内再分 `include/`（头文件，只放声明）与 `src/`（源文件，放实现），`src/` 根目录下只有两个可执行文件的源文件；每个模块各有自己的 `CMakeLists.txt`。

```text
CMakeLists.txt                     项目设置（C++17、警告级别、可选 sanitizer）+ 子目录调度
├── src/CMakeLists.txt             两个可执行文件 dagflow / dagflow_benchmark
│   ├── main.cpp, benchmark_main.cpp
│   └── <模块>/
│       ├── include/*.h            头文件：只有声明
│       ├── src/*.cpp              源文件：只有实现
│       └── CMakeLists.txt         该模块的静态库 target
├── test/CMakeLists.txt            全部 16 个测试（单元 + 集成 + 跨语言校验）
```

五个模块与对应的库：

| 模块目录 | 库 | 内容 |
|---|---|---|
| src/model | dagflow_model | 文本校验 |
| src/structures | dagflow_structures | 图、哈希索引、队列、有序表、堆、图编辑 |
| src/algorithms | dagflow_algorithms | 拓扑排序、找环、串行/多处理器调度、AOE |
| src/services | dagflow_services | 独立校验、策略比较、基准 |
| src/io | dagflow_io | CSV 解析、语义校验、导出 |

依赖方向是单向的：`model → structures → algorithms → services → io`，可执行文件只链接最上面的 `dagflow_io` 与 `dagflow_services`；代码里 `#include` 只写头文件名（如 `#include "TaskGraph.h"`），搜索路径由各模块自己的 `include/` 目录提供。

重点阅读：[数据结构知识地图](doc/knowledge_map.md)（教材指定版本、先修、基础、进阶、扩充路线）、[需求追踪](doc/requirements.md)、[性能实验](doc/benchmark.md)、[导出协议](doc/export_schema.md)、[开发日志](doc/development_log.md)、[预报告验收](doc/pre_report.md)。

## 性能与测试

```bash
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release -j
ctest --test-dir build-release --output-on-failure
./build-release/dagflow_benchmark 10000 11 > output/bench.csv
cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DDAGFLOW_SANITIZERS=ON
cmake --build build-asan -j
ctest --test-dir build-asan --output-on-failure
```

正常示例15任务/23边：串行工期64、等待61；双处理器Priority工期39，FIFO和Critical工期36达到理论下界。上述是模拟时间单位，不是实际运行毫秒。固定种子基准在旧P5本地Release环境实测100/1000/10000任务，万级宽图线性表60.091ms、堆1.702ms（P50，非普适速度结论）；窄图线性表可能更快。

浏览器测试为可选开发工具，普通用户无需安装Python包：`python test/browser/studio_test.py output/demo output/bench.csv`（需要 Playwright 与 Chromium，CHROMIUM 环境变量可指定路径；样例需2处理器Critical及3行基准）。

## 边界与已知限制

核心算法非抢占、同质处理器、虚拟时间，无真实任务执行；推荐仅在四种策略中比较。图编辑用重建事务；导出拒绝已有目录，但不保证并发或崩溃下的原子性。散列期望常数探测，最坏线性；重复边检查扫描出边。独立验证器按就绪时刻排序并维护独立辅助有序集合，时间 O(e+n log n)（固定1–8处理器）；十万任务完整导出已实测，极端高出度建图仍可能较慢。可视化展示限额见导入指南，浏览器只进行结构/时序交叉校验。尚未运行远程CI；教材正文未提供，知识地图不标注未核实页码；STL辅助用途仍以课程要求为准。报告、最终演示视频未开始。

## 报告前加固与压力测试

见 [doc/hardening_tests.md](doc/hardening_tests.md)：1174张独立参考DAG、37568次调度对照、10万任务小顶堆/AOE压力、22种非法输入、300项UTF-8回读、320份真实C++导出包与浏览器校验。新增加固测试可用 `ctest --test-dir build -R hardening --output-on-failure` 执行；Node（可选）存在时注册跨语言矩阵，无npm依赖。CSV现在严格检查UTF-8、NUL及换行，仍支持UTF-8 BOM和CRLF。P6e 已完成 GCC Debug、GCC Release、Clang ASan/UBSan 三套完整 CTest，各16/16（含Node跨语言测试）。普通桌面双击打开与实际用户环境仍需验收；远程CI运行结果另行确认。当前不是最终报告版本，不保证无缺陷。
