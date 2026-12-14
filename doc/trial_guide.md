# DagFlow Lab · P6e 试用候选版 / 验收指南

此版本供用户实际试用，不是最终课程报告或提交包。Linux 容器已验证；用户 Ubuntu 22.04 实机、普通浏览器本地导航及其他操作系统待确认。

## 1. 一键试用（Ubuntu/Linux）

需要 C++17 编译器、CMake ≥3.16、Python 3、Bash；Node.js 可选（安装时 CTest 增加跨语言矩阵）。不需要 ROS/CUDA/NVWA、数据库、前端框架、联网服务或 sudo。私有仓库克隆需要已授权的 GitHub 登录。

```bash
git clone https://github.com/haotongyu38-commits/dagflow-lab.git
cd dagflow-lab
bash scripts/try.sh
```

如果已经克隆，只在 dagflow-lab 根目录执行 `git pull --ff-only`（有本地改动请先自行处理），再运行脚本。脚本只写本仓库 `build-trial` 与 `output/trial.XXXXXX`，不删除已有数据。设置 `DAGFLOW_JOBS=4` 可指定编译并行数。它构建 Release、执行全量已注册 CTest、生成正常图双处理器 Critical 的6个真实CSV、千任务三类基准及单文件 HTML，并打印完整路径。没有 Node 时会少注册跨语言用例；若测试失败，脚本停止，保留日志与运行目录。运行日志为 configure.log、build.log、test.log。

在浏览器打开输出路径中的 DagFlow_Studio.html，默认显示真实示例，无需再导入；可用“恢复内置示例”返回。网页只展示已有 C++ 结果，修改策略或处理器必须重新执行 C++。手机预览器可能禁止执行 JavaScript，请优先使用桌面 Chrome/Firefox/Edge。

## 2. 实机验收清单

| 操作 | 预期结果 |
|---|---|
| 打开单文件 HTML | 15任务、23依赖、工期36、利用率88.9%、可选关键路径7节点 |
| 点击 J12 | 3个前驱 J09/J10/J11，显示任务详细时序 |
| 切换关键路径、拖动时间轴、播放 | 关键任务高亮，时刻正确更新 |
| 导入 demo_bundle 的6个CSV | 结果与内置示例一致 |
| 仅导入两个原始CSV | 只显示依赖图，无甘特图；播放禁用 |
| 导入 benchmark.csv | 3种图形性能表 |
| 导入环图 data/normal/tasks.csv 和 data/invalid/cycle_deps.csv | 图状态有环，不显示可执行调度；注意把环文件复制命名为 deps.csv 后再在网页选择，CLI可直接使用原文件名 |
| 导入错误表头、缺失任务引用 | 明确拒绝，保留上次成功视图 |
| CLI 选择菜单4、10、11、12、14 | 串行64、关键路径36；双处理器 Priority39，Critical/FIFO36；菜单14两目标推荐 |
| 菜单13编辑、15保存、1重新载入 | 修改内容可保留；合法编辑使旧调度失效 |

## 3. 自建数据与新策略

```bash
mkdir -p output
./build-trial/dagflow --export /path/to/tasks.csv /path/to/deps.csv 2 FIFO output/my_case
python3 scripts/make_studio.py output/my_case output/my_case.html
```

输出目录和 HTML 文件须尚不存在。处理器可为1–8，策略为 Priority/FIFO/Shortest/Critical。CLI 交互运行 `./build-trial/dagflow`。详细字段和正式数据规模要求见 [data_import.md](data_import.md)。单文件页面会嵌入真实CSV，请勿包含或分享私人数据。也可直接打开原 visualization/dashboard.html，选择自己导出的6个文件。

## 4. P6e 本地实测记录

- 恢复原12项测试及P6d三项测试的完整构建输入；旧测试文件与已有Git blob哈希一致。P6d基线Release完整15/15通过。
- 独立验证器改用提交结果的完成时间推导释放时间，排序后使用辅助 `std::set<pair<Time,int>>` 重放；不使用核心调度器/手写堆/有序线性表。时间 O(e+n log n)（m≤8），额外 O(n+m)。M2/M3/E1/M5指定核心算法不变。学习资料保留历史扫描版本思想。
- 新增 `hardening_validator_scale`：链式、宽图、分层各100000任务，1/2/8处理器×四策略，共36个调度结果验证及篡改拒绝。原37,568次独立参考和跨语言矩阵继续通过。
- GCC Debug、GCC Release、Clang Debug ASan/UBSan 完整 CTest 各16/16（Node存在）；本地实测总测试用时分别15.03、2.83、34.96秒。不是目标机器耗时承诺。ASan/UBSan无告警。
- 同一10000任务宽图、2处理器Critical全量导出：原版1.85秒、新版0.02秒（`/usr/bin/time` 单次墙钟读数，含CSV读写及验证；低分辨率且共享机器，不作为可靠加速倍数）。六份CSV逐字节一致。
- 新版100000任务宽图、2处理器Critical完整导出：0.34秒，约27748KB进程峰值RSS，六文件共约6.9MiB；工期525000、总等待34561975000、利用率1、验证PASS。单次本地实测，不代表所有高出度图。Node真实导出包解析通过。
- `bash scripts/try.sh` 实际从新构建目录运行，16/16、六文件、三行基准和单文件HTML生成成功。原两套Chromium交互测试及新增standalone_test.py通过；单文件本地导航在容器被管理员策略拦截，使用完全相同的HTML在新页面set_content验证。首次回退脚本在被拦截页面上下文销毁，修复为新页面后通过。

仍需实机确认：桌面双击打开、私有仓库认证、Ubuntu22.04目标工具链；未测试Windows/macOS。远程CI需依据实际运行结果判断。原有边界：导出不保证崩溃/并发原子性，高出度重复边检查仍线性扫描出边，大图绘制限额，底层英文提示，十万宽图有序线性表完整基准未测。报告、演示视频尚未开始。不保证绝对无缺陷。
