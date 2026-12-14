# P6d — 报告前加固与扩展测试（2026-12-14）

本轮仅优化软件与测试，不撰写正式课程设计报告。基线为 `e41bd66528e66a5513e5e8fcc6344f55255b2816`。本轮在独立临时目录重建并核对所测模块的 Git blob 哈希；未获取完整旧测试树，因此没有宣称重新执行全部历史 CTest。以下是实际执行的新增测试和原浏览器回归。

## 已复现、修复的问题

1. CSV 表头在浏览器中使用 `join(',')` 比较，合并字段的伪造表头可通过。改为逐列、逐字段精确比较。
2. C++ 读取器接受裸回车和不合法 UTF-8/NUL，可能造成读入与导出、网页解释不一致。加入严格 UTF-8 检查（拒绝过长编码、代理区、超 Unicode 范围、截断字节及 NUL），允许 UTF-8 BOM、LF/CRLF、合法中文和四字节字符；任务写入同样检查。拒绝末尾裸 CR 和字段内 CR/LF。浏览器使用 fatal TextDecoder，统一空白规则。
3. 关键路径表只验证局部余量，协同篡改指标与比较表时，就绪峰值也可能失真。浏览器独立计算 DAG 最早/最晚时间、关键路径长度与释放/派发事件峰值；不替代 C++ 调度器。限制比较工期、等待上界，基准统计必须符合整数范围及 P95≥P50。
4. 任务数超过500时，搜索找到的任务可能不在下拉框；大图关闭甘特图时旧时间标签残留。现在选择超出列表的任务时临时加入对应选项，时间标签始终反映当前数据；大图仍限制绘制以保证响应性。

## 新增测试结果（真实执行）

| 测试 | 数据与断言 | 实际结果 |
|---|---|---|
| 核心独立参考 | 固定排列下5顶点的1024种向前边子集 + 150张1–40顶点乱序随机DAG；4处理器配置×4策略×2结构；与逐时间单位扫描参考逐行比较 | 1174张图、37568次调度比较 PASS；AOE ES/LS及完整路径同时检查 |
| 规模与64位 | 100000任务链式与宽图，时长均20；单处理器小顶堆 | 链式工期2000000、等待0；宽图工期2000000、总等待99999000000；PASS |
| 输入与回读 | 22个错误输入（UTF-8、CR/NUL、引号、越界、重复ID/边、未知引用等），300个含中文/emoji/引号/逗号任务的BOM+CRLF链式CSV | 22/22拒绝并保留旧图，300任务无损回读；无末尾换行正常 |
| C++/浏览器接口 | 20张1–30顶点乱序DAG × 4处理器配置 × 4策略，真实C++ ExportBundle导出，再用C++载入原图、浏览器解析校验 | 320/320完整数据包通过 |
| 浏览器参考数据 | 100张合成DAG × 4配置 × 4策略，由独立参考生成；另外4个伪造/篡改包 | 1600/1600合法包通过；4/4异常拒绝 |
| 原浏览器交互 | 正常15任务真实C++导出包，原 studio_test.py | PASS，导入/拓扑/关键路径/选择/搜索/播放/基准/错误保护/环/移动布局 |
| 新浏览器交互 | 真实C++导出的501任务宽图、非法UTF-8/NUL/表头、3种非法基准、回切小图 | PASS；第501项选中、时间标签251/251、绘制限制与恢复均正确 |

核心、IO、跨语言测试分别直接用 GCC `-O0 -g`、GCC `-O2` 与 Clang `-O1 -g -fsanitize=address,undefined` 编译执行，结果均通过；本轮没有将历史12/12 CTest结果冒充新版本全量执行结果。浏览器为 Chromium/Playwright，容器 `file://` 导航被阻止，使用原HTML和JS内联测试；普通桌面双击导航仍待实机确认。没有运行远程CI。

## 复现（完整仓库）

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
ctest --test-dir build --output-on-failure
# 单独执行新加固测试
ctest --test-dir build -R hardening --output-on-failure
# Node可选；不依赖npm包
node test/browser/validation_test.js
```

Node存在时 CTest 注册跨语言矩阵；没有Node时仍执行C++两项新增测试。完整仓库CMake配置在本轮新增了上述入口；旧测试树未完整取回，需在完整克隆后运行。Chromium交互测试需 `playwright` 和 Chromium。正常包用 README 的 `--export` 示例生成；501任务用下列方式生成：

```bash
mkdir -p output/studio_stress_input
python - <<'PY'
from pathlib import Path
p=Path('output/studio_stress_input')
(p/'tasks.csv').write_text('id,name,duration,priority\n'+''.join(f'T{i},synthetic,1,1\n' for i in range(501)),encoding='utf-8')
(p/'deps.csv').write_text('from,to\n',encoding='utf-8')
PY
./build/dagflow --export output/studio_stress_input/tasks.csv output/studio_stress_input/deps.csv 2 FIFO output/large_bundle
# 使用新的、不存在的输出目录；normal_bundle 为15任务/2处理器/Critical导出。
python test/browser/studio_stress_test.py output/normal_bundle output/large_bundle output/bench.csv
```

## 仍存在的边界

- 100000任务测试为核心小顶堆与AOE压力测试，并非十万任务宽图线性表基准、全量独立验证或六CSV导出（后者含平方级验证）。不宣称所有规模都达到性能目标。
- 五顶点穷举为一个固定拓扑排列下的全部边组合，另用乱序随机图覆盖编号不等于拓扑序，非全部可能的调度输入。
- 不支持引号内换行；仍有高出度重复边扫描、导出崩溃/并发原子性、远程CI及实际桌面环境验证限制。可视化上限200节点/3000边、500任务甘特图与表格展示；大数据可搜索查看任务。
- 浏览器验证结构、时序、AOE和统计，不独立复算所有四种策略；策略正确性由C++独立验证及参考模拟测试保证。测试通过并不等于数学上无缺陷或任意DAG最优。

## P6e 后续更新

上述 P6d 的完整旧测试缺失与独立验证器平方级限制已在 P6e 解决。当前验证采用释放时间排序、独立有序集合重放，保留策略/资源/依赖/统计验证，不调用核心调度器；36个十万任务调度结果以及篡改检测通过。三套完整CTest各16/16，实际十万任务完整导出与JS解析也通过。详见 [trial_guide.md](trial_guide.md)。高出度重复边扫描、崩溃/并发导出原子性、桌面实机与远程CI状态仍需单独核实。
