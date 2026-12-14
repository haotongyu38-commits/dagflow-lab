# 架构草案

CLI → 应用服务 → 算法 → 数据结构；CSV IO 单独负责解析/写出。

| 模块 | 职责 | P1 接口讨论 |
|---|---|---|
| model | 任务原始字段、调度记录 | Task、ScheduleResult |
| structures | 邻接表、入度、队列、线性表、堆 | TaskGraph: addTask, addDependency, findTask, vertexCount, edgeCount, inDegree, 后继遍历 |
| io | CSV 校验、错误行定位、事务式载入 | load(tasksPath, depsPath)；失败保持旧图 |
| algorithms | Kahn、调度、关键路径、归并排序 | 输入只读 TaskGraph，返回独立结果 |
| services | 统计、校验、基准测试 | 独立验证器 |
| ui | 菜单、文本时间轴 | 不直接操作图内部内存 |

P1 实现前要决定数组容量增长、所有权/析构及复制移动语义、CSV引号和UTF-8 BOM处理。建议数组式邻接表，编号线性查找作为初始版本；后续按需自实现散列索引。错误消息含文件名、行号及原因。

P1 自测：正常图顶点15/边23、J12入度3；单任务图；未知编号；重复编号和边；负时长；空文件；错误格式；失败不覆盖旧图。
