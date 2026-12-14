# DagFlow Lab

数据结构课程设计题目二十九：任务调度与依赖综合管理系统。

当前版本 **0.1.0 / P5**：M1–M6、E1–E3、图编辑及P5创新功能已实现。Debug、Release、ASan/UBSan 本地 CTest 各11/11。P6可视化和最终交付待开发。
独立项目，不依赖 NVWA、ROS、CUDA 或外部网络服务。

## 构建与运行

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/dagflow data/normal/tasks.csv data/normal/deps.csv
```

可选内存检查：`cmake -S . -B build-asan -DDAGFLOW_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug`。

## 数据格式

UTF-8 CSV，`tasks.csv` 表头 `id,name,duration,priority`，`deps.csv` 表头 `from,to`。
边 from → to 表示 from 完成后 to 才可执行。任务编号唯一非空，名称非空，时长 1–20，优先级 1–10（小值优先）。正式数据由学生自建；当前 data 中为 AI 辅助构造的示意练习数据，请自行审核、调整并说明来源。

## 开发状态

- P0：工程骨架与设计草案
- P1：邻接表、CSV语义校验、事务式建图完成；已集成菜单（见 doc/p1_graph_contract.md）
- P2：M2 自实现循环队列、Kahn 与环检测完成；已集成菜单
- P3：M3–M6 有序线性表、动态调度、时序统计、归并排序、查询、报告保存、菜单完成
- P4：E1–E3 小顶堆、AOE、1–8处理器事件模拟、任务与依赖事务式编辑已实现。菜单10–13。
- P5：菜单14四策略比较与独立验证；菜单3定位具体环。固定种子随机回归已完成；大规模基准与自实现编号散列表完成；菜单15图CSV保存、16验证后高级结果导出；菜单14给出最短工期/最少等待两种推荐。
- P6：离线可视化、报告、演示（TODO）

设计与验收依据见 `doc/requirements.md`。核心结构与算法由学生独立编写、理解、测试；AI 辅助范围应如实写入报告。教师对 STL 的要求优先于此草案。

直接运行 `./build/dagflow` 进入菜单；两个文件路径参数可直接执行批处理。输出报告为两个 CSV 风格区段的文本（建议 .txt）。区间查询采用半开区间 [begin,end)。

## 性能实验

Release 下运行 `./build-release/dagflow_benchmark 10000 11`，输出链式、宽图与分层图的 CSV 性能数据。先按 doc/benchmark.md 构建。实测 100/1000/10000 任务结果见 doc/benchmark_20261214.csv。

## 数据导出

菜单15保存当前图到一个不存在的新目录；菜单16选择处理器数和策略，导出当前图、调度、指标、关键路径和策略比较共6个CSV，见 doc/export_schema.md。可使用菜单1重新载入导出的 tasks.csv/deps.csv。不会覆盖已有目录。
