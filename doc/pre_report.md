# P6 预报告验收（2026-12-14）

此文件记录软件验收和学习准备，不是九章课程设计报告。尚未开始正式报告、演示视频和最终提交目录包装。

## 真实验证

在本地 Linux 容器从新构建目录编译：GCC Debug、GCC Release、Clang ASan/UBSan 三套 CTest 均 **12/12** 通过。远程 CI 未执行。浏览器用 Chromium/Playwright 运行真实 DOM 交互测试：导入、DAG、关键路径筛选、选择、搜索、时间滑条、播放、性能表、无效输入、数据篡改、环图、移动布局通过，无页面脚本异常。容器禁止直接 file:// 或 HTTP 页面导航，浏览器测试使用 set_content 内联本地原脚本；普通桌面浏览器双击打开方式仍需现场验证。截图为真实页面运行截图，非设计稿。

## 测试用例表

| 编号 | 类型 | 输入/操作 | 预期输出 | 实际输出 | 是否通过 | 备注 |
|---|---|---|---|---|---|---|
| T01 | 正常 | normal 两个CSV | 15任务、23边 | Loaded 15 tasks, 23 dependencies | 通过 | CLI |
| T02 | 正常 | p2_topology | 所有边满足拓扑顺序、重复执行不改原入度 | CTest PASS | 通过 | 独立断言 |
| T03 | 正常 | normal 串行 | 工期64、总等待61、峰值3 | Makespan: 64; Total wait: 61; Peak ready: 3 | 通过 | p3_schedule核对全部时序 |
| T04 | 正常 | p4_advanced | 两队列一致、AOE36、并行满足依赖 | P4 heap equivalence, AOE, parallel and simultaneous completion tests passed | 通过 | 单元测试 |
| T05 | 正常 | p4_editor | 编辑及失败保护 | P4 transactional edit and rescheduling tests passed | 通过 | 单元测试 |
| T06 | 正常 | p5_export | 导出再读、推荐一致 | P5 export round trip and recommendation checks passed | 通过 | 中文及特殊字符 |
| T07 | 边界 | boundary 两个CSV | 单任务工期5、等待0、峰值1 | Makespan: 5; Total wait: 0; Peak ready: 1 | 通过 | CLI |
| T08 | 边界 | normal tasks + header-only deps | 15个任务均就绪、工期64 | Makespan: 64; Total wait: 446; Peak ready: 15 | 通过 | CLI |
| T09 | 边界 | p1_graph/p3_schedule | J12入度3，同优先级输入顺序 | CTest PASS，15项实际执行顺序和时间核对 | 通过 | 单元断言 |
| T10 | 异常 | normal + cycle_deps | 判环、退出2 | Cycle detected; Cycle path: J01 J04 J08 J11 J13 J14 J15 J01; rc=2 | 通过 | CLI |
| T11 | 异常 | normal + unknown_deps | 未知编号 | deps.csv: line 2: unknown task: UNKNOWN; rc=1 | 通过 | CLI |
| T12 | 异常 | negative_tasks + 空依赖 | 拒绝负时长 | tasks.csv: line 2: duplicate ID or out-of-range duration/priority: J01; rc=1 | 通过 | CLI |
| T13 | 异常 | empty_tasks + 空依赖 | 空文件提示 | tasks.csv: empty CSV; rc=1 | 通过 | CLI |
| T14 | 异常 | malformed_tasks + 空依赖 | 字段错误提示 | tasks.csv: line 2: invalid task fields; rc=1 | 通过 | CLI |
| T15 | 异常 | 菜单 bad、未加载选4 | 拒绝后返回菜单 | Invalid menu choice; Load a graph first | 通过 | CLI |
| T16 | 正常/异常 | p5_policy | 随机验证及篡改拒绝 | 1920 random DAG schedules validated; mutation and cycle checks passed | 通过 | 60张图×4资源×4策略×2结构 |
| T17 | 正常/异常 | p6_pre_report | 批处理导出工期36、环拒绝、保存退出工期64 | CTest PASS | 通过 | 集成断言 |
| T18 | 正常/异常 | studio_test.py | 导入、交互、损坏包拒绝、移动布局 | Studio browser test passed | 通过 | Chromium内联测试 |

## 实测证据复现

按 README 构建，运行 `./build/dagflow --export data/normal/tasks.csv data/normal/deps.csv 2 Critical output/demo`，应获得6个CSV，指标工期36、总等待5、利用率88.8889%、验证PASS。基准使用 `./build-release/dagflow_benchmark 10000 11 > output/bench.csv`；测试可选 `python test/browser/studio_test.py output/demo output/bench.csv`。浏览器测试会写 output/studio-desktop.png 与 studio-mobile.png；截图来自真实加载后的页面，不覆盖源数据。历史P5基准见 benchmark_20261214.csv；新机器的计算耗时可能不同。

## 代码审查、修复及剩余限制

- 补齐菜单17保存并退出，原菜单0仍明确直接退出；增加 `--export` 批处理，保持旧CLI语法；中文菜单标题，英文底层提示保留。
- 可视化数据与核心算法分离，浏览器使用 textContent 避免将外部字段解释为 HTML；限制大图绘制，拒绝不完整或明显不一致的导出文件；错误导入保留上次成功视图。
- 修复关键路径单独显示时按最早开始排序、图数据替换后时钟标签清空；初始缩放80%。浏览器测试因环境策略改用内联页面，不将该限制当作软件缺陷已完全消除。
- 当前仍有工程限制：导出不保证崩溃/并发原子性；边重复检查高出度可能慢；验证器平方级；10万任务未做全量基准；不支持字段内换行；当时未做UTF-8字节有效性检查（P6d已加固）；浏览器限额与本地运行环境见导入指南。尚无远程CI证据。
- M1–M6、E1–E3及附加模块已有本地验收；需要任课教师最终确认 STL辅助范围、提交文件命名和使用说明。正式九章报告、演示视频、现场答辩与提交包尚未开始；应使用实际运行截图和测试数据，不伪造证据。

## P6d 加固补充

本轮新增独立穷举/随机核心测试、十万任务64位压力、严格UTF-8/CSV输入、320个真实导出包跨语言回读与浏览器扩展测试，详见 [hardening_tests.md](hardening_tests.md)。修复伪造表头、裸CR/非法UTF-8/NUL、关键路径和就绪峰值校验、大图选择与时间标签。新加固测试实际通过；历史完整12项CTest本轮未重新全部执行，不得将历史结果当成本轮新结果。正式报告仍未开始。

## P6e 试用候选版

全量恢复旧测试与新增测试，GCC Debug、GCC Release、Clang ASan/UBSan 均16/16通过（含Node）。独立验证器从历史平方级扫描改为 O(e+n log n) 的释放时刻排序与独立有序集合重放；36个十万任务结果验证通过，十万宽图完整六文件导出及JavaScript校验通过。实际一键试用和单文件HTML交互通过，普通桌面 file:// 导航仍受测试环境限制。详见 [试用指南](trial_guide.md)。
