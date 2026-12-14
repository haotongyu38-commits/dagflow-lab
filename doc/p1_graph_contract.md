# P1 图结构实现契约

当前完成 CSV 词法解析辅助模块（AI 编写）；M1 尚未通过。核心邻接表由学生实现。

- Task: id/name 字符串，duration/priority 整数；验证范围与唯一性。
- TaskGraph: addTask(Task), addDependency(from,to), findTask(id), vertexCount(), edgeCount(), inDegree(index), firstEdge(index), nextEdge(edge), edgeTo(edge), task(index)。无后继用 -1，索引非法应有明确错误处理。
- 数组式邻接表：每顶点 head，边记录 to/next；容量增长时确保所有权安全，避免浅复制和越界。编号初版线性查找。
- Loader: 先解析两份 CSV 至临时数据，再校验表头、字段数量、整数完整转换、合法范围、重复编号/边、未知引用；成功后整体替换现有图，失败保持旧图。空依赖表合法，空任务表非法。环图允许建图，由 P2 判环。
- CSV helper 使用 vector 仅作文件解析缓冲，不代替指定核心容器；不支持引号内换行，不校验 UTF-8 字节序列。若教师禁止全部 STL 容器，应改写辅助缓冲。
- 验收：normal 15/23、J12 入度3；boundary 1/0；异常数据拒绝；cycle 图建图成功但 P2 必须判环；重复编号/边、整数越界、失败后旧图保持不变均需测试。
