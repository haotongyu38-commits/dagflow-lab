# P3 本地验证记录

Debug 与 ASan/UBSan 均在本地 CMake/CTest 执行，6/6 通过（p0_smoke, p1_csv_reader, p1_graph, p2_topology, p3_schedule, p3_menu）。未执行远程 CI。

正常数据实测：

| ID | ready | start | finish | wait |
|---|---:|---:|---:|---:|
| J01 | 0 | 0 | 4 | 0 |
| J02 | 0 | 4 | 7 | 4 |
| J04 | 7 | 7 | 12 | 0 |
| J03 | 4 | 12 | 18 | 8 |
| J07 | 18 | 18 | 21 | 0 |
| J06 | 18 | 21 | 29 | 3 |
| J09 | 29 | 29 | 35 | 0 |
| J10 | 29 | 35 | 40 | 6 |
| J05 | 7 | 40 | 42 | 33 |
| J08 | 42 | 42 | 46 | 0 |
| J11 | 46 | 46 | 48 | 0 |
| J12 | 48 | 48 | 55 | 0 |
| J13 | 48 | 55 | 59 | 7 |
| J14 | 59 | 59 | 62 | 0 |
| J15 | 62 | 62 | 64 | 0 |

工期64、等待61、平均等待4.06667、就绪峰值3。测试断言参考独立逐步扫描就绪集合的计算结果。菜单测试覆盖非法菜单、未加载保护、读入、拓扑、调度、排序、前驱、区间、保存、非法读入保留结果、环图清除旧结果和拒绝调度。

复现：cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug；cmake --build build -j；ctest --test-dir build --output-on-failure。内存检查另用 -DDAGFLOW_SANITIZERS=ON。
