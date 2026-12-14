# 自建数据导入与可视化操作指南

## 1. 准备两个 CSV 文件

课程数据必须为自建抽象示意，禁止真实个人信息、真实地理坐标、行政边界、涉密数据、在线服务和第三方数据源。你可以自己设计软件构建流程、实验设备初始化、虚拟生产线、课程任务等，不必沿用默认数据。两个文件均使用 UTF-8（可含BOM），支持 LF/CRLF、双引号和逗号转义，不支持字段内换行。

`tasks.csv` 固定表头：

```csv
id,name,duration,priority
A,准备,3,2
B,初始化,2,1
C,"融合,检查",5,1
D,收尾,2,3
```

`deps.csv` 固定表头：

```csv
from,to
A,C
B,C
C,D
```

这是新手手算/边界练习，不是正式提交数据。A,C 表示 A 完成后 C 才能执行；不要反写方向。ID唯一且非空、名称非空、duration整数1–20、priority整数1–10（越小越优先）。ID必须在两个文件完全一致（不要多空格、自动转数字）。重复边拒绝；自环或普通环可读入但不能调度。无依赖时 deps.csv 只保留表头。正式数据≥15任务、≥20边、至少一个任务有3个以上前驱、≥2零入度起点、≥1零出度终点，另准备含环和格式错误文件。

## 2. 从表格制作自建数据

在 Excel/WPS 或文本编辑器中创建两张独立表，第一行严格使用英文表头（不能添加 depends 列、合并单元格或额外说明行）。ID列设文本格式防止前导零丢失；不要使用公式输出浮点数。分别另存为 UTF-8 CSV，依赖拆成一边一行。若原设计表有 depends 字段（例如 C 的前驱 A;B），转换为 A,C 和 B,C 两行。不要直接将 xlsx 文件交给程序。数据文件不必位于仓库，可使用任意可读的绝对路径。

## 3. 导入并计算

构建见 README；在项目根目录运行：

```bash
./build/dagflow
```

输入菜单1，然后输入两个文件路径（可含空格，不用额外引号）；菜单2看顶点、边、入度，菜单3判环，菜单4执行有序表调度。菜单12配置1–8个虚拟处理器；菜单14比较四种策略；菜单13可编辑。加载失败保留旧图/结果，成功加载或编辑后重新调度。

菜单15保存当前编辑后的任务图到新的目录；菜单16导出完整可视化包（6个CSV）；菜单17保存并退出，若已有串行结果则导出串行完整包，否则保存图。菜单0直接退出，不自动覆盖文件。目标目录须不存在且父目录存在。

也可直接批处理（适合教师现场替换数据）：

```bash
./build/dagflow /path/to/tasks.csv /path/to/deps.csv
./build/dagflow --export /path/to/tasks.csv /path/to/deps.csv 2 Critical output/my_case
```

策略名区分大小写：Priority、FIFO、Shortest、Critical。`output/my_case` 必须是新目录，必要时先 `mkdir -p output`。含环或无效输入不会生成高级结果包。

## 4. 在 DagFlow Studio 查看结果

在普通浏览器打开 `visualization/dashboard.html`（与 dashboard.js 保持同目录）。点击选择文件，选中导出目录中的 **全部6个 CSV**，不是选整个目录、zip或xlsx。浏览器只读本地文件，无需网络、服务器、npm或Python运行时。

- 只看图：也可只选择 tasks.csv 和 deps.csv，环图会显示判环提示；其余视图为空。
- 完整调度：同时选 tasks/deps/schedule/metrics/critical/comparison。切换CPU数或策略需要让C++重新导出，再选择新的一组文件；页面播放仅改变展示时刻，不重新调度。
- 节点、任务表和甘特图支持点选，右侧查看前驱后继、时间和余量；使用缩放、关键路径过滤、搜索与播放滑条。
- 性能：独立选择 `doc/benchmark_20261214.csv` 或 `./build-release/dagflow_benchmark 10000 11 > output/bench.csv` 的结果，查看真实计算耗时。

展示保护：任务输入最多100000，拓扑图最多200节点/3000边（可过滤关键路径），时间轴最多500任务，表格搜索后展示前500条；大图用C++与CSV进行完整分析。浏览器检查结构和部分时序一致性，不替代独立C++策略重放验证；仅接受完整同一批导出文件，不保证识别所有可能的外部篡改。嵌入换行不支持。若浏览器限制本地文件或脚本执行，可用常规桌面浏览器打开；可选 Python 本机静态预览 `python3 -m http.server 8000 --bind 127.0.0.1 --directory visualization` 后打开 `http://127.0.0.1:8000/dashboard.html`，不使用外部网络服务。

导出字段定义见 [export_schema.md](export_schema.md)。

### P6d 输入格式加固

C++ 和网页均拒绝非法 UTF-8、NUL 字节、裸 CR 和引号内换行；合法 UTF-8 BOM、LF、CRLF、中文、emoji、引号转义及逗号字段仍可使用。网页额外交叉校验最早/最晚时刻、关键路径长度及就绪集合峰值。超过500任务时可通过搜索选择后续任务，但甘特图仍受展示上限限制。详情见 [加固测试](hardening_tests.md)。

### P6e 一键试用

在项目根目录运行 `bash scripts/try.sh`，它会生成新的 `output/trial.XXXXXX/DagFlow_Studio.html`（内置本次 C++ 真实输出），可直接浏览器打开并用文件选择器导入自建图或完整结果包。想为自己的导出包生成单文件页面，执行 `python3 scripts/make_studio.py output/my_case output/my_case.html`。目标文件不能已存在；页面会嵌入该包数据，请不要把含私人信息的页面发给他人。课程数据须自建示意。
