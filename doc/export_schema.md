# P5c 导出协议（P6 输入契约）

菜单15：仅导出 tasks.csv、deps.csv，可保存环图供后续修复。
菜单16：指定1–8处理器及4种策略，先验证4种策略，再重新计算并验证所选结果，导出以下6个UTF-8 CSV文件。
- tasks.csv: id,name,duration,priority（输入顺序保留）
- deps.csv: from,to（依赖方向为前驱到后继，重读保留邻接遍历顺序）
- schedule.csv: id,cpu,ready,start,finish,wait（CPU从1开始，时间区间半开）
- metrics.csv: metric,value（policy,processors,makespan,total_wait,average_wait,peak_ready,critical_length,lower_bound,utilization,validation；utilization为0–1比例）
- critical.csv: id,earliest,latest,slack,on_selected_path（标志1表示选中关键路径上的任务；slack为0表示关键活动，不一定属于该条路径）
- comparison.csv: policy,makespan,total_wait,peak_ready,gap,fastest,least_wait（两个推荐标志各有且仅有一个1）

CSV支持引号、逗号、双引号转义；字段不支持嵌入换行，与现有读取器一致。目录必须不存在且父目录已存在；普通写入失败尝试回滚本次创建文件。不覆盖已有目录，但不保证进程异常退出或并发第三方修改时的完整事务性。

推荐最短工期：先比较makespan，再比较总等待。推荐最少等待：先比较总等待，再比较makespan。完全平局按Priority、FIFO、Shortest、Critical顺序选择。仅在四种已测策略中推荐，不保证所有DAG的全局最优。独立扫描验证器耗时平方级，导出与性能基准分离。

正常样例2处理器、Critical导出实测：makespan=36,total_wait=5,peak_ready=3,lower_bound=36,utilization=0.888888888888889,validation=PASS。菜单14推荐FIFO（最短工期）、Priority（最少等待）；Critical与FIFO并列，Shortest与Priority并列。
