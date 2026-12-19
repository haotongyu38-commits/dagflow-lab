# 算法逐行精讲（配合源码阅读）

本文只讲**已实现并跑通的代码**，每段都给出文件、行号、不变量、复杂度与真实运行数据。
配套设计提纲见 `doc/algorithms.md`，验收口径见 `doc/requirements.md`。

## 0. 文件 → 算法 → 题目编号 对照表

| 环节 | 算法 | 位置 | 核心数据结构 | 题目编号 |
|---|---|---|---|---|
| 建图 | 数组式邻接表 + 入度表 | `src/structures/include/TaskGraph.h` + `src/structures/src/TaskGraph.cpp` | `Vertex[]`、`Edge[]` 链式后继 | **M1** |
| 编号索引 | FNV-1a + 开放寻址线性探测 | `src/structures/src/TaskGraph.cpp:8-15` | `int[] ids_`，存 `index+1` | **M1** |
| 拓扑排序 | Kahn（BFS 式入度递减） | `src/algorithms/src/TopologicalSort.cpp` | 自实现循环队列 | **M2** |
| 判环还原 | 三色迭代 DFS，回边即环 | `src/algorithms/src/CyclePath.cpp` | 显式栈 `Frame{u,edge}` | **M2** |
| 串行调度 | 有序线性表就绪调度 | `src/structures/src/OrderedList.cpp` + `src/algorithms/src/PriorityScheduler.cpp` | 尾部最优、pop O(1) | **M3** |
| 统计输出 | 时间轴 / 工期 / 平均等待 / 就绪峰值 | `src/algorithms/src/PriorityScheduler.cpp:39-41,76-82` | — | **M4** |
| 排序 | 自实现稳定归并排序 | `src/algorithms/src/PriorityScheduler.cpp:26-35` | 外部缓冲 `tmp` | **M5** |
| 查询 | 前驱/后继/区间 | `src/algorithms/src/PriorityScheduler.cpp:62-75` | 邻接表 + 行扫描 | **M5** |
| 菜单 | 非法输入处理 | `src/main.cpp` | — | **M6** |
| 并行/堆调度 | 小顶堆 + 事件驱动模拟 | `src/structures/src/MinHeap.cpp` + `src/algorithms/src/AdvancedScheduler.cpp` | 上浮/下沉、`running[8]` | **E1 / E3** |
| 策略 | 四种比较键（全序） | `src/structures/src/ReadyOrder.cpp` | `better(a,b)` | E1 |
| 关键路径 | AOE 活动在边上 + 正反两遍 DP | `src/algorithms/src/AdvancedScheduler.cpp:116-201` | 拆点 `2i / 2i+1` | **E2** |
| 尾秩 | 逆拓扑 DP | `src/algorithms/src/AdvancedScheduler.cpp:11-27` | 一遍反向扫描 | E1（Critical 策略） |
| 交叉校验 | 独立事件重放 | `src/services/src/ResultValidator.cpp` | `std::set<pair<Time,int>>` | E2/E3 证据 |

真实运行（`data/normal`，15 任务 / 23 边）作为全文的例子：

```
拓扑序: J01 J02 J03 J05 J04 J08 J07 J06 J11 J10 J09 J13 J12 J14 J15
串行:   makespan=64 totalWait=61 avgWait=4.0667 peak=3
AOE:    理论工期=36 关键活动=7 关键路径 J01 J03 J06 J09 J12 J14 J15
并行2:  makespan=39 totalWait=3 peak=2 利用率=82.05%
下界:   max(36, 64/2=32) = 36；FIFO/Critical 命中下界
```

---

## 1. TaskGraph：邻接表 + 入度 + 哈希编号索引

### 1.1 为什么是"数组 + 链式 next"而不是 `vector<vector<int>>`

```cpp
// src/structures/include/TaskGraph.h
7: struct Task { std::string id, name; int duration = 0, priority = 0; };
8: struct Edge { int to = -1, next = -1; };  // next 为同源下一条边
10:     struct Vertex { Task task; int head = -1, degree = 0; };  // 出边表头与入度
11:     std::unique_ptr<Vertex[]> vertices_;
12:     std::unique_ptr<Edge[]> edges_;
13:     int n_ = 0, e_ = 0, vc_ = 0, ec_ = 0;  // 现有数与容量
```

- 第 10 行把**任务数据、后继链表头 `head`、入度 `degree`** 放在同一个 `Vertex` 里。三者都是"每顶点一份"的信息，放在一起展开成连续数组，遍历后继时 `vertices_[u].head` 与任务字段处在同一 cache line 附近，这是邻接表相对"边表 + 多次扫描"的局部性优势。
- 第 8 行 `Edge` 只有 `to` 和 `next`：不需要 `weight`，因为本题任务时长挂在**顶点**上，边只表达"先后约束"，权为 0。
- 第 11–12 行用 `unique_ptr<T[]>` 一次分配：建图后容量固定，`addTask` 只是游标自增，没有 `vector` 的扩容与搬移，因此**单次插入是严格 O(1)**，这对后面"读入建图 O(n+e)"的复杂度推导是前提。
- 第 13 行的 `vc_/ec_` 与 `n_/e_` 分离，是为了 `addDependency` 能区分"容量用尽"（返回 false 且不破坏图）与"重复边"（也返回 false）。二者都失败，但语义不同，测试分别覆盖。

### 1.2 头插法建边与入度维护

```cpp
// src/structures/src/TaskGraph.cpp
42: bool TaskGraph::addDependency(int from, int to) {
43:     checkVertex(from); checkVertex(to);
44:     if (e_ == ec_) return false;
45:     for (int i=firstEdge(from); i!=-1; i=nextEdge(i)) if (edgeTo(i)==to) return false;  // 重复边直接拒绝
46:     edges_[e_] = {to, vertices_[from].head}; vertices_[from].head = e_++;  // 头插法建边，接到原表头
47:     ++vertices_[to].degree; return true;  // 后继入度加一
48: }
```

- 第 45 行是**重复边检测**，必须逐个后继比较，代价 O(outdeg(from))。所以"建图期望 O(n+e)"里每一对同源出边还要互相比较一次：**星形图**（一个源点连 n−1 条边）退化为 O(n²)。**这一点基准没有覆盖**：`Benchmark.cpp:14` 的 `wide` 形其实是 `0` 条边（`shape==Shape::Wide?0:...`），`layered` 形每点出度固定 3，所以测到的建图耗时主要由边数决定（1 万顶点：chain 9999 边 → 0.59 ms，layered 29904 边 → 1.21 ms，与边数近似线性）。报告里若要说"建图是 O(n+e)"，须限定"在出度有界的图上"，并把星形列为已知最坏情形。
- 第 46 行是**头插**：新边的 `next` 指向旧表头，然后表头改指新边。这样单次插入 O(1)，代价是**后继遍历顺序与插入顺序相反**。CSV 中 `J01,J03` 先出现、`J01,J04` 后出现，打印出来是 `J01 -> J04 J03`（真实输出可验证）。全项目有三处代码显式处理这个反转：
  - `GraphEditor.cpp:41-54`：重建图时先收集目标再**倒序**回插，保持遍历顺序不变；
  - `ExportBundle.cpp:39-46`：写 deps.csv 时用 `rbegin/rend` 倒序输出，保证导出再导入是同构的；
  - Kahn 的拓扑序因此也受此影响（见 §3 的 trace）。
- 第 47 行维护入度，是后续"入度表"功能与 Kahn 的零入度判断的唯一数据来源，**只有这一条写路径**，不会出现入度与边数不一致。

### 1.3 哈希索引：为什么要自己写，以及 `index+1` 的技巧

```cpp
// src/structures/src/TaskGraph.cpp
8: std::size_t TaskGraph::idSlot(const std::string& id) const {
9:     std::uint64_t h = 14695981039346656037ULL;  // FNV-1a 初始常量
10:     for (unsigned char c : id) { h ^= c; h *= 1099511628211ULL; }  // 逐字符异或再乘质数
11:     std::size_t slot = static_cast<std::size_t>(h) & (idCapacity_-1);  // 取模定位起始槽
12:     while (ids_[slot] && vertices_[ids_[slot]-1].task.id != id)  // 线性探测找空槽或自身
13:         slot = (slot+1) & (idCapacity_-1);
14:     return slot;
15: }
```

- 第 9–10 行 FNV-1a：逐字节 `xor` 再乘质数，无查表、无状态，对短 ASCII 编号（`J01`）分布良好且实现只有两行。
- 第 11 行要求 `idCapacity_` 是 2 的幂（构造函数第 20–25 行翻倍到 `2*vertices`），这样才能把取模换成按位与，避免 `%` 的除法开销。
- **关键设计**：第 12 行 `ids_[slot]` 为 0 表示空槽，非空则存 `index+1`。因为顶点下标 0 是合法值，如果直接存 `index`，就无法用 0 表示"空"。这是一个把哨兵值塞进值域的经典技巧，`findTask` 里 `ids_[idSlot(id)]-1` 一行完成"查不到返回 -1"。
- 第 12 行同时是探测终止条件：**槽为空（没这个 id）** 或 **槽里的 id 相等（找到）**。注意比较用的是 `vertices_[ids_[slot]-1].task.id`，即槽里存的是下标、真实字符串在顶点数组里——索引不复制字符串，`Vertex` 拥有唯一副本。
- 装载因子由 `idCapacity_ >= 2*n` 保证 ≤ 0.5，线性探测的平均探测数 ≤ 1.5，读入建图从"每个依赖边线性查找编号 O(n)"降为期望 O(1)。**没有这个索引，`loadTasks` 里每条依赖两次数编号就是 O(e·n)**，1 万条边时足以毁掉整体复杂度。

### 1.4 容量/语义校验集中在 `addTask`

```cpp
// src/structures/src/TaskGraph.cpp
38:     if (n_ == vc_ || !validTaskText(t.id) || !validTaskText(t.name) || t.duration < 1 || t.duration > 20 || t.priority < 1 || t.priority > 10 || findTask(t.id) != -1) return false;
39:     const auto slot = idSlot(t.id);
40:     vertices_[n_].task = t; ids_[slot] = ++n_; return true;  // 存任务并写入下标+1
```

- 第 38 行（TaskGraph.cpp）把"容量、文本合法性（非空白、无裸换行、严格 UTF-8）、时长 1–20、优先级 1–10、编号唯一"一次判完。任何一条不满足都返回 false 且**不修改任何状态**，这使 `loadTasks` 能实现"失败保留旧图"的事务语义（先往新图 `next` 里建，全部成功才 `graph.swap(next)`）。
- 第 39–40 行（TaskGraph.cpp）顺序不能颠倒：必须先算 `slot` 再改 `n_`，因为 `idSlot` 的探测终止依赖"槽为空"，此时新顶点还没入索引。`ids_[slot] = ++n_` 一个表达式同时写入 `index+1` 并推进游标。

---

## 2. CircularQueue：自实现循环队列

```cpp
// src/structures/include/CircularQueue.h
8:     int capacity_, head_=0, tail_=0, size_=0;  // 队头/队尾下标与元素数
// src/structures/src/CircularQueue.cpp
9: bool CircularQueue::enqueue(int v) noexcept {
10:     if(size_==capacity_) return false;  // 队满拒绝入队
11:     data_[tail_]=v; if(++tail_==capacity_) tail_=0; ++size_; return true;  // 队尾写到头则回绕
12: }
13: bool CircularQueue::dequeue(int& v) noexcept {
14:     if(empty()) return false;  // 队空无元素可出
15:     v=data_[head_]; if(++head_==capacity_) head_=0; --size_; return true;  // 队头移出后回绕
16: }
```

- **用 `size_` 而不是"留一个空位"区分队满队空**。这是循环队列最容易出错的地方：`head_==tail_` 既可能是空也可能是满，所以要么牺牲一个槽位，要么额外维护计数。这里选计数，好处是容量 `n` 能装 `n` 个元素（Kahn 中最多同时入队 n 个，正好够用，见 `TopologicalSort.cpp:8`）。
- 第 11、15 行（CircularQueue.cpp）的 `if(++tail_==capacity_) tail_=0` 是环形回绕：先自增再判等，比 `tail_=(tail_+1)%capacity_` 少一次除法。
- `noexcept` + 返回 `bool` 而不是抛异常：队列溢出在 Kahn 里**逻辑上不可能发生**（每顶点入队一次），真发生了用返回值暴露比抛异常更适合教学演示与嵌入式风格。
- 复杂度：入队/出队均摊 O(1)，空间 O(capacity)。

---

## 3. Kahn 拓扑排序：逐行

```cpp
// src/algorithms/src/TopologicalSort.cpp
4: TopologyResult topologicalSort(const TaskGraph& g) {
5:     const int n=g.vertexCount();
6:     TopologyResult r; r.order=std::make_unique<int[]>(n);  // 结果数组按出队顺序填
7:     auto degree=std::make_unique<int[]>(n);  // 入度副本，不改原图
8:     CircularQueue q(n);  // 自实现循环队列
9:     for(int i=0;i<n;++i) { degree[i]=g.inDegree(i); if(degree[i]==0) q.enqueue(i); }  // 零入度先入队
10:     int u;
11:     while(q.dequeue(u)) {  // 队列空即全部排完
12:         r.order[r.count++]=u;  // 出队即写入拓扑序
13:         for(int j=g.firstEdge(u);j!=-1;j=g.nextEdge(j)) {  // 遍历 u 的所有出边
14:             const int v=g.edgeTo(j); if(--degree[v]==0) q.enqueue(v);  // 入度降到 0 才入队
15:         }
16:     }
17:     r.acyclic=r.count==n; return r;  // 个数等于总数才算无环
18: }
```

逐行：

- **第 7 行**：`degree` 是**入度的工作副本**。图本身是只读的（`const TaskGraph&`），因为调度/关键路径/校验都要反复读同一张图，若在图上原地减入度，一次运行后图就废了。这也保证了"运行状态独立于原图"（项目规则）。
- **第 8 行**：队列容量直接给 `n`。Kahn 中每个顶点**至多入队一次**（只有当它的入度被减到 0 时才入队，而入度只减不增），所以容量 n 绝不溢出。
- **第 9 行**：初始零入度顶点按**顶点下标升序**入队 —— 这决定了并列时的出队顺序，是"同优先级按原始输入顺序"在拓扑序上的体现。
- **第 11 行**：`while(q.dequeue(u))` 把"取队头"和"非空判断"合成一个表达式，`dequeue` 返回 false 就是队空。
- **第 12 行**：只要出队就立刻写进 `order`。这是 Kahn 的核心断言：**一个顶点被弹出的时刻，它的所有入边都已处理完**（因为入度归零才可能入队）。
- **第 14 行**：`--degree[v]==0` 是前置自减，先减再比。注意**只有减到恰好 0 才入队**，减到负或仍正都不入队；重复边已被 `addDependency` 拒绝，所以不会出现同一条边被算两次导致入度提前归零。
- **第 17 行**：`r.acyclic = (count == n)`。**正确性**：若图无环，Kahn 必然输出全部 n 个顶点；若图有环，环上每个顶点的入度永远 ≥ 1（环内前驱不会被弹出），永远进不了队列，因此 `count < n`。且必须有 `count < n` 时才可能留下环，两个方向都成立，所以这是充要判据。

复杂度：外层弹出 n 次，内层对每条边访问一次（邻接表每条边只在"它的源点被弹出"时被扫一次），总时间 **O(n+e)**；空间是入度副本 + 队列 + 输出数组，**O(n)**。

真实 trace（`data/normal`）：

```
初始零入度: [J01, J02]
弹 J01 → 后继(头插顺序) J04 入度 2→1, J03 入度 1→0 ⇒ 入队 J03   队列[J02,J03]
弹 J02 → J05 入度 1→0 入队; J04 入度 1→0 入队                    队列[J03,J05,J04]
弹 J03 → J07 1→…, J06 …                                         队列[J05,J04]
弹 J05 → J08 2→1
弹 J04 → J08 1→0 入队, J07 0 入队, J06 0 入队
...
最终顺序: J01 J02 J03 J05 J04 J08 J07 J06 J11 J10 J09 J13 J12 J14 J15
```

注意 `J05` 在 `J03` 之前出队、`J08` 在 `J07` 之前出队：这不是错误，而是"零入度即入队"的 BFS 语义 + 头插导致的边序共同决定的**一个**合法拓扑序。拓扑序不唯一，这正是 P3 要求"不能直接把拓扑序当执行顺序"的原因（见 §5）。

---

## 4. cyclePath：三色迭代 DFS 还原具体环

```cpp
// src/algorithms/src/CyclePath.cpp
4: std::vector<int> cyclePath(const TaskGraph& g) {
5:     const int n=g.vertexCount();
6:     struct Frame {int u,edge;};  // 栈帧：当前顶点与还要检查的出边
7:     std::vector<unsigned char> color(n,0);std::vector<int> position(n,-1);std::vector<Frame> stack;  // 0 白 1 灰 2 黑
8:     for(int root=0;root<n;++root) {  // 逐个未访问点作根
9:         if(color[root]) continue;
10:         color[root]=1;position[root]=0;stack.push_back({root,g.firstEdge(root)});  // 入栈并染灰
11:         while(!stack.empty()) {
12:             auto& f=stack.back();  // 取栈顶帧，代替递归
13:             if(f.edge==-1) {color[f.u]=2;position[f.u]=-1;stack.pop_back();continue;}  // 边看完就染黑出栈
14:             const int v=g.edgeTo(f.edge);f.edge=g.nextEdge(f.edge);  // 先取终点再推进游标
15:             if(color[v]==1) {  // 指向灰色顶点即有环
16:                 std::vector<int> path;for(std::size_t i=static_cast<std::size_t>(position[v]);i<stack.size();++i) path.push_back(stack[i].u);
17:                 path.push_back(v);return path;  // 再补一次 v 首尾闭合
18:             }
19:             if(!color[v]) {color[v]=1;position[v]=static_cast<int>(stack.size());stack.push_back({v,g.firstEdge(v)});}  // 白色则压栈
20:         }
21:     }
22:     return {};  // 遍历完无环
23: }
```

- **第 7 行**（CyclePath.cpp）：`color` 0=白（未访问）1=灰（在当前 DFS 栈上）2=黑（子树已完成）；`position[v]` 是 v 在栈里的下标，用来 O(1) 截取环；`Frame` 保存"当前顶点 + 下一条待扫的边"，用显式栈模拟递归。
- **为什么要迭代**：任务链可达上万（`data` 与基准里的 chain 形 10000 顶点），递归 DFS 会爆栈。第 13 行（CyclePath.cpp）的 `if` 分支（子树扫完才弹栈并染黑）正是递归回溯的手写展开。
- **第 10 行**（CyclePath.cpp）：外层 root 循环保证非连通/多起点图也能全覆盖；`position[root]=0` 因为压栈后它就是栈底。
- **第 14 行**（CyclePath.cpp）：**先取边再推进游标**，这样从 `f.edge` 读到的 `to` 与后续推进互不干扰。`f` 是 `stack.back()` 的引用，但 `f.edge` 的修改在 `stack.push_back` 之前完成（第 19 行才 push，可能引起 vector 重分配使 `f` 悬空），所以**任何使用 `f` 之后到 push 之间都不能再碰 `f`** ——第 19 行的写法遵守了这条纪律。
- **第 15–18 行**（CyclePath.cpp）：`color[v]==1` 说明 v 是当前栈上的祖先，边 (u,v) 是**回边**，环就是"栈中 v 到栈顶"这一段再加回 v。第 16 行从 `position[v]` 截到栈顶，第 17 行把 v 再补一次形成闭环（`J01 → J03 → J01`），便于打印可读。
- **第 19 行**（CyclePath.cpp）：只有白点才深入。黑点（已完成子树）直接跳过——这是 DFS 正确性的关键，黑点意味着不存在通往当前栈的环。自环 `i → i` 也走第 15 行分支，得到 `[i, i]`。
- **第 22 行**（CyclePath.cpp）：遍历完仍无回边 ⇒ 无环，返回空 vector，调用方（`main.cpp:26`）只在 `!acyclic` 时才调用它，因此正常路径不会白跑这一遍。

复杂度 **O(n+e)**（每个顶点入栈一次、每条边扫一次），空间 O(n)。

---

## 5. 有序线性表就绪调度（P3）

### 5.1 OrderedList 本体

```cpp
// src/structures/include/OrderedList.h
5:     // 有序线性表：最左最差、最右最优，取出最优是 O(1)
6:     class OrderedList
10:         std::unique_ptr<int[]> items_;  // 定长数组，最右最优
11:         int size_ = 0;
// src/structures/src/OrderedList.cpp
6:     void OrderedList::push(int v)
7:     {
8:         if (size_ == g_.vertexCount())  // 表满则拒绝插入
9:             throw std::logic_error("ready list full");
10:         int i = size_;  // 从尾部空位开始挪
11:         while (i > 0 && better(items_[i - 1], v))  // 前一个更优就让位
12:         {
13:             items_[i] = items_[i - 1];  // 更优元素右移一格
14:             --i;
15:         }
16:         items_[i] = v;  // 空位填入新元素
17:         ++size_;
18:     }
19:     int OrderedList::pop()
20:     {
21:         if (!size_)  // 空表不能取
22:             throw std::logic_error("ready list empty");
23:         return items_[--size_];  // 最右最优，O(1) 取出
24:     }
```

- **布局约定**：`items_[0]` 是**最差**、`items_[size_-1]` 是**最好**（`better` 为真表示前者更优）。
- **第 11–15 行**（OrderedList.cpp）：从尾部往前扫，凡是"比 v 更好"的元素依次**整体后移一格**，直到遇到不比 v 好的元素，v 落在它后面。插入完成后数组仍保持"差 → 好"有序。因为 `better` 在 `ReadyOrder` 里是**全序**（见 §7），插入位置唯一，所以表内不存在并列顺序问题。
- **第 16–17 行**（OrderedList.cpp）：`items_[i] = v;` 与 `++size_;` 是先写后自增，`i` 是最终落点，中间靠第 11–15 行的搬移腾出空位。
- **第 19–24 行**（OrderedList.cpp）：`pop` 直接取尾部并 `--size_`，**O(1)**。这就是这个设计的目的：**把代价从"取出"转移到"插入"**。取出是每次调度必经的一步（n 次），插入也只 n 次，但取出常被放在时间关键路径上；更重要的是，与堆对比教学时，这个 O(1) 取出正好暴露"只看取最值耗时堆会输"（见 §6.3）。
- 容量按 `vertexCount()` 预留，就绪队列装不下第二个同顶点（每顶点只入队一次），全项目一致。

### 5.2 prioritySchedule 主循环

```cpp
// src/algorithms/src/PriorityScheduler.cpp
5: ScheduleResult prioritySchedule(const TaskGraph& g) {
6:     ScheduleResult s; int n=g.vertexCount();
7:     s.rows=std::make_unique<ScheduledTask[]>(n);  // 每个任务预留一行
8:     auto degree=std::make_unique<int[]>(n);  // 入度副本，不改原图
9:     auto ready=std::make_unique<Time[]>(n);  // 最早可开始时刻
10:     OrderedList q(g);  // 有序线性表作就绪集合
11:     for(int i=0;i<n;++i) { degree[i]=g.inDegree(i); if(!degree[i]) q.push(i); }  // 入度为零就先入就绪集合
12:     s.peak=q.size();  // 初始就绪数计入峰值
13:     while(q.size()) {  // 就绪集合空即结束
14:         int u=q.pop(); Time start=s.makespan, finish=start+g.task(u).duration;  // 取优先级最高者，机器不空闲
15:         s.rows[s.count++]={u,ready[u],start,finish};  // 记录一行调度时序
16:         s.totalWait+=start-ready[u]; s.makespan=finish;  // 等待=开始-就绪；推进总工期
17:         for(int e=g.firstEdge(u);e!=-1;e=g.nextEdge(e)) {
18:             int v=g.edgeTo(e); if(--degree[v]==0) { ready[v]=finish; q.push(v); }  // 入度降到零才就绪
19:         }
20:         if(q.size()>s.peak) s.peak=q.size();  // 更新就绪集合峰值
21:     }
22:     if(s.count!=n || n==0) return {}; // 有环时不能把半截时间轴当结果交出去
23:     s.valid=true; return s;
24: }
```

- **第 9 行 `ready[v]`** 的语义是**该任务最早可开始时刻**（release time），不是"开始时刻"。它只由前驱的完成时刻决定：第 18 行 `ready[v]=finish`，且 v 恰好在**最后一个前驱完成时**入度归零，所以赋的就是"所有前驱都完成"的时刻。初值 0 对零入度顶点正好是"一开始就能开始"。
- **骨架与 Kahn 相同**：都是"入度递减 + 零入度入容器"。**唯一区别是容器的取出顺序**：Kahn 用 FIFO 队列（得到某个拓扑序），这里用优先级有序表（得到按 priority 的执行序）。**为什么仍然合法**：合法性来自"只有入度归零的任务才能进就绪表"，而取出只发生在就绪表内，所以执行序天然满足所有前驱已完成，仍是拓扑序的一个**子集约束下的排列**——它不是"输出一个拓扑序"，而是"在每个时刻从当前可执行集合里挑最优"。
- **第 14 行**：串行单资源，`start = s.makespan` 即"上一个任务完成即开工"，从不空等；`finish = start + duration`。
- **第 16 行**：`s.makespan=finish` 直接覆盖，因为 `finish` 单调递增。于是**单资源下 makespan 恒等于所有 duration 之和**（本例 64 = 4+3+6+5+2+8+3+4+6+5+2+7+4+3+2）。换句话说，串行下改优先级只改变等待分布，不改变总工期——这是必须在报告里说清的一条，否则会误以为"优先级能缩短串行工期"。
- **第 15、16 行**：`wait = start - ready`（`ScheduledTask::wait()`），`totalWait` 累加。真实输出里 `J05` 在 t=7 就绪、t=40 才开工，wait=33，是"低优先级被长期饿死"的直观例子（p5 vs 前面全是 p1–p3）。
- **第 20 行**：`peak` 在**每轮结束时**测量，度量的是"就绪表峰值长度"= 系统同时可执行任务数的上界。首次在 12 行单独测一次，是为了覆盖"所有零入度顶点一次性就绪"这一瞬间（大宽图 peak 可能就发生在第 0 时刻，之后不再增长）。本例 peak=3。
- **第 22 行**：`s.count != n` 表示有顶点永远没能就绪 ⇒ 有环。此时**返回空结果而不是半截时间轴**，避免把"环导致的部分调度"当成合法结论；`main.cpp:100` 据此打印 `Cycle detected`。

复杂度推导（报告必需）：n 次 pop 共 O(n)；n 次 push，第 k 次插入最坏搬移 r_k 次，`Σ r_k ≤ Σ (当时表长) ≤ O(n·r_max)`，其中 `r_max = peak`；边的扫描 O(e)。故 **O(n + e + n·peak)**，最坏 O(n²)，本例 O(15 + 23 + 15·3)。

真实 trace（`data/normal`，priority 小值优先，同值按下标）：

```
t=0  就绪{J01(p1),J02(p1)} → J01(idx0)      J01[0,4]
t=4  就绪{J02(p1),J04(p2),J03(p3)} → J02      J02[4,7]  wait=4
t=7  就绪{J04(p2),J03(p3),J05(p5)} → J04      J04[7,12] wait=0
t=12 就绪{J03(p3),J05(p5)} → J03              J03[12,18] wait=8
t=18 就绪{J07(p2),J06(p4),J05(p5)} → J07      J07[18,21]
...  J05 一直被 p1/p2/p4 压低，直到 t=40 才执行      J05[40,42] wait=33
```

---

## 6. MinHeap：自实现小顶堆

```cpp
// src/structures/include/MinHeap.h
10:     bool better(int a,int b) const { return order_.better(g_,a,b); }
// src/structures/src/MinHeap.cpp
6:     void MinHeap::push(int v)
7:     {
8:         if (n_ == g_.vertexCount())
9:             throw std::logic_error("heap full"); // 容量等于顶点数
10:         int i = n_++;                            // i 是新元素落点
11:         while (i > 0 && better(v, a_[(i - 1) / 2]))
12:         {
13:             a_[i] = a_[(i - 1) / 2];
14:             i = (i - 1) / 2;
15:         }          // 上浮：父节点下拉填空位
16:         a_[i] = v; // 落到最终位置
17:     }
18:     int MinHeap::pop()
19:     {
20:         if (!n_)
21:             throw std::logic_error("heap empty"); // 空堆不能取
22:         const int best = a_[0], v = a_[--n_];     // 堆顶最优，末尾顶上
23:         if (!n_)
24:             return best; // 只剩一个直接返回
25:         int i = 0;
26:         while (i < n_ / 2)
27:         {                      // i<n_/2 即还有孩子
28:             int c = 2 * i + 1; // 左孩子下标
29:             if (c + 1 < n_ && better(a_[c + 1], a_[c]))
30:                 ++c; // 取更优的孩子
31:             if (!better(a_[c], v))
32:                 break; // 孩子不如 v 就停
33:             a_[i] = a_[c];
34:             i = c; // 下沉：孩子上移填空位
35:         }
36:         a_[i] = v;
37:         return best; // 落位并返回最值
38:     }
```

### 6.1 push：上浮（sift-up）

- **第 10 行**（MinHeap.cpp）：`int i=n_++` 先取"新元素要放的位置"再自增，所以 `i` 是新元素的下标，`n_` 已更新。随后第 11–15 行是"挖坑法"：不必每次真交换，先把父节点**下拉**到空位 `a_[i]`，自己一路向上，最后第 16 行一次性落位 —— 一次赋值 vs 三次赋值。
- **第 11 行条件**（MinHeap.cpp）：`i>0` 保证不越过根；`better(v, a_[(i-1)/2])` 是"新元素比父更优"。`(i-1)/2` 是二叉堆的父下标公式（整数除法向下取整），对 0-based 数组正确：孩子 1,2 → 父 0；3,4 → 父 1。
- 每次上浮最多 `⌊log2(n+1)⌋` 层，所以 **push O(log n)**。

### 6.2 pop：下沉（sift-down）

- **第 22 行**（MinHeap.cpp）：`best=a_[0]` 记下堆顶；`v=a_[--n_]` **先自减再把原尾部元素取出来**——尾部元素被"提"到根位置去下沉，同时堆的有效区间缩到 `[0, n_)`，等价于删掉了原堆顶。`if(!n_) return best` 处理"原来只有 1 个元素"的边界（此时 `v` 就是刚弹出的 `best`，不能往下沉）。
- **第 26 行 `while(i<n_/2)`**：`i < n_/2` 恰好等价于"i 有孩子"。推导：i 是内部节点 ⟺ `2i+1 < n_` ⟺ `i < (n_-1)/2`，整数意义下即 `i < n_/2`。所以这个条件是**叶子直接跳出**的剪枝，比每轮再判 `c<n_` 少一次比较。
- **第 28–30 行**（MinHeap.cpp）：`c=2*i+1` 是左孩子；`if(c+1<n_ && better(a_[c+1],a_[c])) ++c;` 在有右孩子且**右孩子更优**时右移，从而 `c` 始终指向**更优的那个孩子**——小顶堆必须与更小的孩子交换，否则换上来的父节点仍大于另一个孩子，堆序被破坏。
- **第 31–34 行**：如果孩子都不比 `v` 优，`v` 就该停在这里，`break`；否则把孩子上提到 `i`，自己继续往下。同样是挖坑法，第 36 行一次性落位。
- **叶子边界**：`2i+1` 可能 ≥ n_ 只在 `i >= n_/2` 时发生，而那时已经跳出循环，所以第 28 行不需要下界检查。

复杂度：**O(log n)** push/pop，`size()`/比较器 `better` 都是 O(1) 常数时间字段读取。

### 6.3 堆与有序表的等价性与真实对比

**等价性**：两者共用同一个 `ReadyOrder::better`，且 `better` 是**严格全序**（见 §7），所以"每次取出的最优元素序列"完全相同。代码里这件事不只是推理，而是被基准测试当断言用：

```cpp
// src/services/src/Benchmark.cpp:48,55,59
if(!equalSchedules(advancedSchedule(warm,1,false),advancedSchedule(warm,1,true))) throw ...;
```

`equalSchedules` 逐行比较 vertex/ready/start/finish/CPU，堆与有序表必须给出**逐字段相同**的调度。这条断言把"两个实现都写错但错得一样"的风险压到很低（还有 §12 的独立校验器做第二道）。

**E1 的实测陷阱**（`doc/benchmark_20261214.csv`，1 万任务）：

| shape | peak | list 完整调度 p50 | heap 完整调度 p50 | list pop ns/任务 | heap pop ns/任务 |
|---|---|---|---|---|---|
| chain | 1 | 0.125 ms | 0.153 ms | 30.1 | 25.6 |
| wide | 10000 | **60.09 ms** | **1.70 ms** | 24.4 | **160.1** |
| layered | 32 | 0.682 ms | 0.973 ms | 22.5 | 67.2 |

结论必须分两列说：
1. **只看"取最值耗时"（pop）**，有序表几乎全面占优（wide 下 24 ns vs 160 ns），因为这列只量了 pop，而有序表的 pop 是 O(1) 取尾部；堆的 pop 每次要下沉 log n 层。
2. **看完整调度耗时**，wide 形（peak=10000）有序表退化为 60 ms，堆只要 1.7 ms——因为有序表的真实代价埋在 **push 的 O(r) 搬移**里，而 `popNs` 插桩（`src/algorithms/src/AdvancedScheduler.cpp:70-75`）只包住了 `q.pop()`。
3. 结论：**"取最值快"≠"整体快"**，必须同时给出完整调度耗时与就绪队列规模，否则实验会得出误导性结论。这也解释了为什么 E1 要求同时比较两者。

计时实现（`src/algorithms/src/AdvancedScheduler.cpp:70-75`）用 `std::chrono::steady_clock`，只把 `q.pop()` 包在两次 `now()` 之间，累加纳秒。`main.cpp:92` 会打印一行 `Single instrumented run; timer overhead included` —— 单次插桩、含计时开销，所以只适合**量级比较**，不能当精确基准；真正的基准在 `benchmark()` 里做 11 次重复取中位数/p95（`src/services/src/Benchmark.cpp:42-64`）。

---

## 7. ReadyOrder：四种策略的比较键与"全序"要求

```cpp
// src/structures/include/ReadyOrder.h
9: struct ReadyOrder {
10:     Policy policy=Policy::Priority;
11:     const std::int64_t* ready=nullptr;  // 就绪时间表，FIFO 用
12:     const std::int64_t* rank=nullptr;  // 尾秩表，Critical 用
13:     bool better(const TaskGraph& g,int a,int b) const;  // a 是否比 b 更该先做
14: };
// src/structures/src/ReadyOrder.cpp
13: bool ReadyOrder::better(const TaskGraph& g,int a,int b) const {
14:     if(policy==Policy::FIFO && ready[a]!=ready[b]) return ready[a]<ready[b];  // 就绪早者更优
15:     if(policy==Policy::Shortest && g.task(a).duration!=g.task(b).duration) return g.task(a).duration<g.task(b).duration;
16:     if(policy==Policy::Critical && rank[a]!=rank[b]) return rank[a]>rank[b];  // 尾秩大者更优
17:     if(policy==Policy::Priority && g.task(a).priority!=g.task(b).priority) return g.task(a).priority<g.task(b).priority;
18:     return a<b;  // 兜底保证严格全序
19: }
```

- **第 14 行 FIFO**（ReadyOrder.cpp）：用 `ready[]`（就绪时刻）升序当键。同一时刻批量就绪的任务 `ready` 相同，落到第 18 行按**顶点下标**（即原始输入顺序）定序。这是**有意为之的确定性选择**，而不是"严格入队序"：真正的入队序取决于 `--degree[v]==0` 的触发顺序（也就是前驱完成处理顺序），虽然也能得到确定结果，但难与"原始输入顺序"这条项目规则对应上，也难以在文档中复现。**报告里必须写明 FIFO 实际语义是"就绪时刻优先，同刻按下标"**，否则属于把实现说成教科书 FIFO。
- **第 15 行 Shortest**：最短任务优先（SJF 式）。注释说的"键在入队前固定"很关键：`duration` 是静态属性，入队后不会变。
- **第 16 行 Critical**：`rank` 是**尾路径长度**（见 §10），这里取**大者优先**，让"剩余最长路径"的任务先上，这就是 list scheduling 里经典的 HLFET / critical-path 启发式。
- **第 17 行 Priority**：优先级**小值优先**（1 最高），同值由第 18 行按输入顺序 —— 直接落实"同优先级按原始输入顺序"。
- **第 18 行**是**兜底的平局裁决**，把四种策略都变成**严格全序**：对任意 a≠b，`better(a,b)` 与 `better(b,a)` 恰有一个为真。这件事被两个实现同时依赖：
  - `OrderedList::push`（§5.1）必须有唯一插入位置；
  - `MinHeap` 必须有唯一堆顶，并且**堆的内部形状不影响取出顺序**，堆与有序表结果才可能逐字段相同（§6.3 的断言）。
- **陷阱（重要）**：键必须在**入队时已固定**，且不能在排队期间变化。`ready` 在入队时刻被赋值、之后不再改；`duration/priority` 是静态字段；`rank` 在调度前一次性算完。如果有人把"已等待时长"之类会随时间增长的量当键，比较器就不再是稳定全序，堆和有序表会给出**不同**结果，`equalSchedules` 会立刻报 `benchmark mismatch`。`ReadyOrder` 顶部的注释 `比较依据在任务入队前就固定，排队期间不再变化`（`ReadyOrder.h` 第 8 行）就是这个不变量的书面形式。
- `rank.get()` 只有在 `Critical` 策略下才非空：`simulate` 第 44–46 行（AdvancedScheduler.cpp）先算 `bottomRanks`，为空（有环）则直接返回失败，避免 `better` 里解引用空指针。

---

## 8. AOE 关键路径：逐行

### 8.1 建模：为什么要把顶点拆成两个事件

```cpp
// src/algorithms/src/AdvancedScheduler.cpp
122:         // 显式建 AOE 图：超级源 2n、超级汇 2n+1，任务 i 是边 2i -> 2i+1
123:         const int source = 2 * n, sink = source + 1, N = sink + 1;
124:         struct Arc
125:         {
126:             int to, next, weight, task;
127:         };
128:         auto head = std::make_unique<int[]>(N);
129:         auto edges = std::make_unique<Arc[]>(3 * n + g.edgeCount());
135:         for (int i = 0; i < n; ++i)
136:         {
137:             add(2 * i, 2 * i + 1, g.task(i).duration, i);  // 任务边以工期为权
138:             if (!g.inDegree(i))
139:                 add(source, 2 * i, 0, -1);
140:             if (g.firstEdge(i) == -1)
141:                 add(2 * i + 1, sink, 0, -1);
142:             for (int e = g.firstEdge(i); e != -1; e = g.nextEdge(e))
143:                 add(2 * i + 1, 2 * g.edgeTo(e), 0, -1);  // 依赖边权为 0
144:         }
```

- **AOE（Activity On Edge）的语义**：边=活动（耗时），顶点=事件（"某任务可开始/已完成"这一时刻）。原图的顶点是任务（权挂在点上，即 AOV 风格），必须**转成 AOE** 才能用"最早/最晚事件时间"这套标准算法。
- **拆点方案**：任务 i 占两个事件，`2i` = 开始事件，`2i+1` = 结束事件，中间连一条权为 `duration` 的边（第 137 行，AdvancedScheduler.cpp）。这是把"点权"转"边权"的标准做法：把点劈成入点、出点，用一条带权边连接。
- **第 143 行**（AdvancedScheduler.cpp）：依赖 `i → j` 变成"i 的结束事件 → j 的开始事件"，权 0 —— 表示 j 只能在 i 完成后开始，本身不耗时间。
- **第 138、140 行（AdvancedScheduler.cpp）+ 统一源汇**：本题有**两个起点（J01/J02）和两个终点（J14/J15 是单终点，但有多个"最后任务"）**。算法要求单源单汇，否则 `ve[sink]/vl[source]` 没有定义。做法是加超级源连所有零入度任务、超级汇收所有零出度任务，权 0。
- **第 129 行（AdvancedScheduler.cpp）容量 `3n + g.edgeCount()`** 的推导：任务边 n 条 + 源边 ≤ n 条 + 汇边 ≤ n 条 + 依赖边 e 条 ⇒ 上界 **3n+e**。若开成 `2n+e` 就会在"所有顶点都是起点且都是终点"的极端图（无边，n 个孤立任务）下溢出。
- **第 120 行（AdvancedScheduler.cpp）的溢出保护**：

```cpp
// src/algorithms/src/AdvancedScheduler.cpp
120:         if (!n || !topo.acyclic || n > (std::numeric_limits<int>::max() - 2) / 3 || g.edgeCount() > std::numeric_limits<int>::max() - 3 * n)
121:             return {};
```

`2n+1` 是最大下标、`3n+e` 是边数上界，两者都要能在 `int` 里表示。这类"先算上界再决定要不要做"的检查，是防止 `3*n` 自身溢出后 `make_unique` 分配过小、随后越界的必要动作。

### 8.2 拓扑序复用：为什么 order[] 可以这样拼

```cpp
// src/algorithms/src/AdvancedScheduler.cpp
145:         auto order = std::make_unique<int[]>(N);
146:         order[0] = source;
147:         order[N - 1] = sink;
148:         for (int i = 0; i < n; ++i)
149:         {
150:             order[2 * i + 1] = 2 * topo.order[i];
151:             order[2 * i + 2] = 2 * topo.order[i] + 1;
152:         }
```

- 事件图里的边只有三种：`2i → 2i+1`（同任务内）、`2i+1 → 2j`（依赖）、源/汇的零权边。**只要把任务顶点按原图拓扑序排好，逐个展开成"开始、结束"两个事件，就得到事件图的一个合法拓扑序**：同任务内 `2i` 先于 `2i+1`；跨任务依赖方向与原图一致，原图拓扑序保证 `i` 在 `j` 之前，所以 `2i+1` 也必在 `2j` 之前。超级源放最前、超级汇放最后同理。
- 这个构造把事件图的拓扑排序**省掉了**（否则又要一次 O(N+E) Kahn）。注意 `topo.order` 是 `TopologyResult` 里的 int 数组，此处只读复用，不影响原图。

### 8.3 正反两遍 DP

```cpp
// src/algorithms/src/AdvancedScheduler.cpp
153:         auto ve = std::make_unique<Time[]>(N), vl = std::make_unique<Time[]>(N);
154:         for (int i = 0; i < N; ++i)
155:         {
156:             int u = order[i];
157:             for (int e = head[u]; e != -1; e = edges[e].next)
158:             {
159:                 const auto &a = edges[e];
160:                 if (ve[u] + a.weight > ve[a.to])  // 正向取最长路
161:                     ve[a.to] = ve[u] + a.weight;
162:             }
163:         }
164:         for (int i = 0; i < N; ++i)
165:             vl[i] = ve[sink];
166:         for (int i = N - 1; i >= 0; --i)
167:         {
168:             int u = order[i];
169:             for (int e = head[u]; e != -1; e = edges[e].next)
170:             {
171:                 const auto &a = edges[e];
172:                 if (vl[a.to] - a.weight < vl[u])  // 反向取最短路
173:                     vl[u] = vl[a.to] - a.weight;
174:             }
175:         }
```

- **ve（最早事件时间）**：按拓扑序正向扫描，对每条出边做**最长路**松弛 `ve[to] = max(ve[to], ve[u]+w)`。因为拓扑序保证 `u` 的所有前驱都已在 `u` 之前被处理完，扫描到 `u` 时 `ve[u]` 已是终值 —— 这就是 DAG 上 DP 的标准论证。`ve` 无需显式初始化为 0（`make_unique` 对数组值初始化）也没有负权，所以从 0 起步正确。
- **vl（最晚事件时间）**：初值取 `ve[sink]`（总工期）——含义是"在不推迟总工期的前提下，每个事件最晚能发生在什么时候"；然后按**逆拓扑序**扫描，用 `vl[u] = min(vl[u], vl[to]-w)` 从后继往回推。逆序扫描的正确性对称于上：处理 `u` 时它的所有后继已定稿。
- **为什么必须拓扑序而不能用顶点编号**：编号顺序与约束无关，用编号扫会漏松弛（先算的下游后又被更新），结果偏小。

### 8.4 任务级 ES/LS 与松弛

```cpp
// src/algorithms/src/AdvancedScheduler.cpp
181:         for (int i = 0; i < n; ++i)
182:         {
183:             r.earliest[i] = ve[2 * i];  // ES 取开始事件
184:             r.latest[i] = vl[2 * i + 1] - g.task(i).duration;  // LS=结束最晚-工期
185:             if (r.earliest[i] == r.latest[i])  // 松弛为 0 即关键
186:                 ++r.criticalCount;
187:         }
```

- **第 183 行**（AdvancedScheduler.cpp）：任务 i 的最早开始时刻就是它的开始事件 `2i` 的 `ve`。
- **第 184 行**（AdvancedScheduler.cpp）：任务 i 的最晚开始时刻 = 结束事件的最晚时间 `vl[2i+1]` 倒推一个工期。**不能用 `vl[2i]`**：`vl[2i]` 是"开始事件最晚发生时间"，它与任务边无关地由后继弧决定，而任务 i 的实际占用区间必须算在结束事件之前。
- **第 185 行**（AdvancedScheduler.cpp）：`ES == LS` ⟺ `slack = 0` ⟺ 关键活动。`criticalCount` 统计**所有**关键活动（可能构成多条关键路径），而 `r.path` 只回溯出**其中一条**。真实数据里 7 个关键活动正好串成一条链 `J01 J03 J06 J09 J12 J14 J15`，所以两者相等；若有多条关键路径，`criticalCount` 会大于 `pathCount`——这行输出在报告里要解释清楚，否则会被质疑。

### 8.5 回溯一条关键路径

```cpp
// src/algorithms/src/AdvancedScheduler.cpp
188:         for (int u = source; u != sink;)
189:         {
190:             int e = head[u];
191:             while (e != -1 && ve[u] + edges[e].weight != vl[edges[e].to])  // 找松弛为 0 的关键弧
192:                 e = edges[e].next;
193:             if (e == -1)
194:                 return {}; // 走不下去说明内部不变量被破坏，正常不会发生
195:             if (edges[e].task >= 0)
196:                 r.path[r.pathCount++] = edges[e].task;
197:             u = edges[e].to;
198:         }
```

- **关键弧判据**：弧 `u → v` 在关键路径上 ⟺ `ve[u] + w(u,v) == vl[v]`。含义是"这条弧的两端时间被完全钉死、没有任何浮动"，等价于该活动的 `e == l`。第 191 行（AdvancedScheduler.cpp）就是这个等式（把 `e(i)=l(j)-w` 移项）。
- **为什么从 source 一定能走到 sink**：关键路径必存在（`ve[sink]` 本身由某条最长路取到），该最长路上每条弧都满足判据，且路径起点必是 source（否则可以再往前接到某个零入度任务的开始事件，长度不变或更长）。第 193–194 行（AdvancedScheduler.cpp）把"找不到"作为**内部不变量被破坏**处理，返回失败而不是继续走野指针——防御式编程，便于测试发现回归。
- **第 195 行**（AdvancedScheduler.cpp）：只有任务边（`task >= 0`）才记入路径；源/汇/依赖弧是零权辅助弧，不属于"活动"。
- **第 197 行**（AdvancedScheduler.cpp）：前进到 `v`，`for` 的第三段留空，推进在循环体内完成。
- 复杂度：两遍线性扫描 + 一次回溯，**O(N + 弧数) = O(n + e)**，空间 O(n+e)。

真实数据（`data/normal`）：

```
AOE 理论工期 36        ← ve[sink]
关键路径 J01 J03 J06 J09 J12 J14 J15   (4+6+8+6+7+3+2 = 36 ✓)
J02 ES=0 LS=2 slack=2     J04 ES=4 LS=5 slack=1     J05 ES=3 LS=16 slack=13
J10 ES=18 LS=19 slack=1   J13 ES=23 LS=27 slack=4   J15 ES=34 LS=34 slack=0
```

`slack` 直接回答"这个任务最多能拖多久而不推迟总工期"：J05 能拖 13 个时间单位，J10 只能拖 1。这也是 `Critical` 策略（尾秩大者优先）的动机。

---

## 9. 多处理器事件驱动模拟：逐行

```cpp
// src/algorithms/src/AdvancedScheduler.cpp
30:         template <class Queue>
31:         AdvancedResult simulate(const TaskGraph &g, int m, bool measure, Policy policy)  // 模板参数决定就绪容器
32:         {
33:             const int n = g.vertexCount();
34:             if (n == 0 || m < 1 || m > 8)
35:                 return {};
47:             Queue q(g, ReadyOrder{policy, ready.get(), rank.get()});
48:             int running[8];
49:             Time end[8] = {};
50:             for (int k = 0; k < m; ++k)
51:                 running[k] = -1;  // -1 表示机器空闲
52:             for (int i = 0; i < n; ++i)
53:             {
54:                 degree[i] = g.inDegree(i);
55:                 if (!degree[i])
56:                     q.push(i);
57:             }
58:             Time now = 0;
59:             int completed = 0;
60:             while (completed < n)
61:             {
62:                 if (q.size() > s.peak)
63:                     s.peak = q.size();
64:                 for (int k = 0; k < m && q.size(); ++k)  // 先给空闲机器派活
65:                     if (running[k] < 0)
66:                     {
67:                         int u;
68:                         if (measure)
69:                         {
70:                             auto t = std::chrono::steady_clock::now();
71:                             u = q.pop();
72:                             a.popNs += std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - t).count();
73:                         }
74:                         else
75:                             u = q.pop();
76:                         running[k] = u;
77:                         end[k] = now + g.task(u).duration;  // 该机器的完成时刻
78:                         a.cpu[s.count] = k;  // 记下用了几号机器
79:                         s.rows[s.count++] = {u, ready[u], now, end[k]};
80:                         s.totalWait += now - ready[u];  // 等待=开始-就绪
81:                     }
82:                 Time next = std::numeric_limits<Time>::max();  // 找最早完工时刻
83:                 for (int k = 0; k < m; ++k)
84:                     if (running[k] >= 0 && end[k] < next)
85:                         next = end[k];
86:                 if (next == std::numeric_limits<Time>::max())
87:                     return {}; // 没人在跑却还没做完，只可能是图有环
88:                 now = next;  // 时间跳到这个完工点
89:                 // 同一时刻完工的必须全部处理完，才允许开始下一轮派活
90:                 for (int k = 0; k < m; ++k)
91:                     if (running[k] >= 0 && end[k] == now)  // 同一时刻完工一起处理
92:                     {
93:                         int u = running[k];
94:                         running[k] = -1;
95:                         ++completed;
96:                         for (int e = g.firstEdge(u); e != -1; e = g.nextEdge(e))
97:                         {
98:                             int v = g.edgeTo(e);
99:                             if (--degree[v] == 0)  // 入度降到零才就绪
100:                             {
101:                                 ready[v] = now;
102:                                 q.push(v);
103:                             }
104:                         }
105:                     }
106:             }
107:             s.makespan = now;  // 完工时刻即总工期
```

- **第 30 行模板 + 第 112–115 行分派**（AdvancedScheduler.cpp）：`simulate<MinHeap>` 与 `simulate<OrderedList>` 完全共享同一份模拟逻辑，只把"就绪容器"作为模板参数换掉。这既避免了复制两份调度代码，也让"堆与有序表结果必须一致"成为编译期就能对照的结构（§6.3 的断言就是拿这两个实例化对拍）。

```cpp
// src/algorithms/src/AdvancedScheduler.cpp
112:     AdvancedResult advancedSchedule(const TaskGraph &g, int processors, bool heap, bool measure, Policy policy)
113:     {
114:         return heap ? detail::simulate<MinHeap>(g, processors, measure, policy) : detail::simulate<OrderedList>(g, processors, measure, policy);
115:     }
```

- **第 34–35 行**（AdvancedScheduler.cpp）：`m<1||m>8` 直接拒绝。`running/end` 是**固定长度 8 的栈数组**（第 48–49 行），所以上界必须在这里守住，否则越界。用栈数组而不是 `vector`，是为了让"处理器数量"这个语义上限（最多 8 台）在类型层面可见，也避免每次调度都分配。
- **第 49 行 `end[8]={}`** + 第 50–51 行 `running[k]=-1`：`-1` 表示空闲，`end[k]` 只在这台机忙时有意义。第 54–56 行把零入度置为就绪，`ready[]` 初值 0。
- **第 60 行主循环条件 `completed < n`**：模拟的是"事件推进"，不是"逐时刻推进"，所以不能写成 `now` 递增。这也是它比逐单位时间扫描高效的根本原因。
- **第 62–63 行**（AdvancedScheduler.cpp）：每轮开始先更新 `peak`，度量的是**派发前**的就绪队列长度 = 真实"排队等机器"的任务数（含本轮即将派发的）。
- **第 64–66 行**：按 CPU 下标升序找空闲机；`q.size()` 在条件里，队列空了立刻停止派发。第 68–75 行的 `measure` 分支只把 `q.pop()` 包进计时，其它逻辑不受影响；`if(measure)` 是运行期分支而不是模板参数，代价是每轮多一次可预测分支，换来的是不用实例化四份代码。
- **第 76–80 行**（AdvancedScheduler.cpp）：`end[k]=now+duration`；把 `(任务, ready, start=now, finish)` 写入时间轴行，并记下该行用了几号 CPU（`a.cpu[]` 与 `s.rows[]` 同下标）。`totalWait` 累加 `now-ready[u]`。
- **第 82–85 行**：推进到下一個"最早完成事件"`next = min{end[k] | 忙}`。
- **第 86–87 行**：若没有任何机器在跑（`next` 仍是哨兵）而 `completed < n`，说明就绪队列空且无人在跑 ⇒ **要么有环（部分任务永远等不到前驱），要么图被阻塞**，立即返回空结果。这是模拟版的"死锁检测"。
- **第 88–89 行**（AdvancedScheduler.cpp）：`now = next`，然后**先批量处理所有在该时刻完成的机器，再回到循环顶部派发**。注释 `同一时刻完工的必须全部处理完，才允许开始下一轮派活` 是硬性规则：如果边完成边派发，就会在"同一时刻另一台机刚完成、其后续也刚就绪"之前抢先派发，导致顺序依赖机器下标，产生**假并行**/不确定结果。批量处理后所有人的 `ready` 都是 `now`，派发时比较器看到的信息完整一致，结果才与机器编号无关。
- **第 99–103 行**（AdvancedScheduler.cpp）：`--degree[v]==0` 才入队，并把 `ready[v]` 记成 `now`（即"最后一个前驱完成时刻"）——这是计算等待时间的唯一来源。
- **第 107 行**：所有任务完成时 `now` 就是最后完成时刻，即 makespan。

真实数据（`data/normal`，m=2，Priority 策略）：

```
J01 CPU1 [0,4]   J02 CPU2 [0,3]   J05 CPU2 [3,5]   J04 CPU1 [4,9]   J03 CPU2 [5,11] wait=1
J08 CPU1 [9,13]  J07 CPU2 [11,14] J06 CPU1 [13,21] J11 CPU2 [14,16] J09 CPU1 [21,27]
J10 CPU2 [21,26] J13 CPU2 [26,30] J12 CPU1 [27,34] J14 CPU1 [34,37] J15 CPU1 [37,39]
makespan=39  totalWait=3  peak=2  利用率 = 64/(2*39) = 82.05%
```

对照 §8 的 AOE 理论工期 36：并行实测 39 > 36，差值 3 是**列表调度的非最优性**，可以逐事件追出来：

```
t=3  J02 完成 → 此刻唯一就绪的只有 J05(优先级最低, p5) → 它占了 CPU2 跑到 t=5
     （J03/J04 要等 J01 在 t=4 完成后才就绪，所以机器"合法地"被低优先级任务抢走）
t=4  J01 完成 → {J04(p2), J03(p3)} → J04 上 CPU1 [4,9]
t=5  CPU2 空出 → J03 才开始 → 比 ES=4 晚 1
t=9  J04 完成 → {J08,J07,J06} 里 J08 先上 CPU1 [9,13]
t=11 J03 完成 → {J07(p2), J06(p4)} → J07 上 CPU2 [11,14]，J06 只能等 CPU1 到 t=13
t=13 J06 上 CPU1 → 结束于 21（AOE 里 ES=10 结束于 18，晚了 3）
```

即：1 个单位的损失发生在 `J03`，又在 `J06` 处放大到 3，沿关键链 `J01→J03→J06→J09→J12→J14→J15` 一路带着，最终 makespan 39 = 36 + 3。这就是"局部最优（每次挑优先级最高的）不等于全局最优"的最小例子。策略比较给出了对照：

```
下界 = max(关键路径 36, 总工作量/机器数 = 32) = 36
Priority 39/3   FIFO 36/5   Shortest 39/3   Critical 36/5
```

`FIFO`/`Critical` 命中下界 36，而 `Priority` 39。下界公式 `max(关键路径, ⌈Σw/m⌉)` 写在 `src/services/src/PolicyReview.cpp:24`，它是**可证明但不能保证达到**的下界——报告里必须这样表述，不能宣称"最优"。

容量与安全：`rows` 与 `cpu` 都按 `n` 预分配（每任务恰好写一行，`s.count` 从 0 递增），`peak` 不会超过 n，`totalWait` 用 64 位 `Time`（`using Time = std::int64_t`），避免长工期累计溢出。

---

## 10. bottomRanks：尾路径秩 DP

```cpp
// src/algorithms/src/AdvancedScheduler.cpp
11:     std::unique_ptr<Time[]> bottomRanks(const TaskGraph &g)  // 计算每个任务的尾秩
12:     {
13:         const auto t = topologicalSort(g);  // 有环则尾秩无定义
14:         if (!t.acyclic)
15:             return {};
16:         auto rank = std::make_unique<Time[]>(g.vertexCount());
17:         for (int i = t.count - 1; i >= 0; --i)  // 必须按逆拓扑序算
18:         {
19:             int u = t.order[i];
20:             Time tail = 0;  // 收集后继里最大尾秩
21:             for (int e = g.firstEdge(u); e != -1; e = g.nextEdge(e))
22:                 if (rank[g.edgeTo(e)] > tail)
23:                     tail = rank[g.edgeTo(e)];
24:             rank[u] = g.task(u).duration + tail;  // 本任务时长加最长后继链
25:         }
26:         return rank;
27:     }
```

- **定义**：`rank[u] = duration(u) + max{ rank[v] | u→v }`，即"从 u 出发到任一终点的最长加权路径长度"。这就是调度文献里的 **bottom level / 尾秩**。
- **第 17 行（AdvancedScheduler.cpp）逆序**：`rank[u]` 依赖所有后继，所以必须按**逆拓扑序**计算（`i` 从 `count-1` 往 0）。这是与 §8 的 `ve` 互为镜像的 DP：`ve` 是自顶向下求"最早开始"，`rank` 是自底向上求"剩余最长路"，两者都是 DAG 上的最长路 DP，只差累加方向和对当前点权重的归属。
- **第 22–23 行（AdvancedScheduler.cpp）**取后继最大值，`tail` 从 0 起，保证出度为 0 的任务 `rank = duration`。
- **第 14–15 行（AdvancedScheduler.cpp）**有环返回空：`rank` 在环上无定义（会无穷大），也防止 `Critical` 策略在有环图上跑。
- **与 AOE 的关系**（报告可写）：`max_u rank[u]` 恰等于 AOE 的理论工期（关键路径长度）——两条最长路 DP 的极值相同；本例 `rank[J01] = 4+6+8+6+7+3+2 = 36`，与 `ve[sink]=36` 一致。

复杂度 **O(n+e)**（含一次拓扑排序），空间 O(n)。

---

## 11. 归并排序：等待排名（自实现排序）

```cpp
// src/algorithms/src/PriorityScheduler.cpp
26: void mergeSort(int* a,int* tmp,int l,int r,const ScheduleResult& s) {
27:     if(r-l<2) return;  // 只剩一个元素天然有序
28:     int m=l+(r-l)/2; mergeSort(a,tmp,l,m,s); mergeSort(a,tmp,m,r,s);  // 切成两半各自递归排好
29:     auto before=[&](int x,int y){const auto& p=s.rows[x];const auto& q=s.rows[y];return p.wait()>q.wait() || (p.wait()==q.wait() && p.vertex<q.vertex);};
30:     int i=l,j=m,k=l;
31:     while(i<m && j<r) tmp[k++]=before(a[j],a[i])?a[j++]:a[i++];  // 相等时取左边，保持稳定
32:     while(i<m) tmp[k++]=a[i++];
33:     while(j<r) tmp[k++]=a[j++];
34:     for(i=l;i<r;++i) a[i]=tmp[i];
35: }
46: std::unique_ptr<int[]> sortByWait(const ScheduleResult& s) {
47:     auto a=std::make_unique<int[]>(s.count),tmp=std::make_unique<int[]>(s.count);
48:     for(int i=0;i<s.count;++i) a[i]=i;
49:     mergeSort(a.get(),tmp.get(),0,s.count,s); return a;
50: }
```

- **第 27 行**：区间长度 < 2 直接返回，递归基。
- **第 28 行**：`m=l+(r-l)/2` 而不是 `(l+r)/2`，避免 `l+r` 溢出（虽然本题 n 很小，但这是自实现排序该有的写法）；左闭右开区间 `[l,r)` 让两个子区间正好是 `[l,m)`、`[m,r)`，且第 27 行只需判一次。
- **第 29 行**比较器：等待时间**降序**，相等时按 `vertex`（输入顺序）升序。注意比较的是**行下标对应的记录**而不是顶点本身，`a` 里存的是行索引（`sortByWait` 第 48 行初始化 `a[i]=i`），这样排序不搬动 `ScheduledTask`（12 字节 × n 的搬移），只搬 4 字节的索引。
- **第 31 行**：`before(a[j],a[i]) ? a[j++] : a[i++]`，即"右半更优先则取右，否则取左"。这个**先比较右、相等取左**的写法是保持**稳定性**的关键：当左右相等（`before` 严格为 false）时取左半元素，左半来自更早的位置，相对次序得以保留。三个条件（`while` 两两 + 收尾两个 `while`）覆盖所有情况。
- **第 34 行**：合并结果先写进 `tmp`，再整体拷回 `a[l..r)`。这是**非原地**归并（O(n) 额外空间），因为原地归并要么 O(n²) 要么实现极复杂；对教学实现，取舍是可接受的。
- **自实现理由**：课程要求核心排序/容器自行实现。这里选归并而不是插入/冒泡，是因为要 **O(n log n)** 且**稳定**（等待时间并列时要保输入顺序，这是项目规则"同优先级按原始输入顺序"的直接应用）。

复杂度：T(n)=2T(n/2)+O(n) ⇒ **O(n log n)**；空间 O(n) 缓冲 + O(log n) 递归深度。递归深度是 log n，不像 DFS 那样与 n 同阶，所以此处用递归是安全的。

---

### 11.5 M5 的查询部分：别把复杂度说高

`src/algorithms/src/PriorityScheduler.cpp:62-75` 里的三个查询，复杂度必须如实写：

```cpp
62: void printTaskQuery(...) {
63:     int v=g.findTask(id); if(v<0) {out<<"Unknown task: "<<id<<'\n'; return;}
65:     for(int u=0;u<g.vertexCount();++u) for(int e=g.firstEdge(u);e!=-1;e=g.nextEdge(e)) if(g.edgeTo(e)==v) out<<' '<<g.task(u).id;
66:     out<<"\nSuccessors:"; for(int e=g.firstEdge(v);e!=-1;e=g.nextEdge(e)) out<<' '<<g.task(g.edgeTo(e)).id;
```

- **编号查找**：走哈希索引，期望 O(1)（§1.3）。
- **后继**：直接遍历 `firstEdge/nextEdge`，O(outdeg(v)) —— 这是邻接表（而非逆邻接表）的天然优势。
- **前驱**：**没有逆邻接表**，只能全图扫一遍出边，O(n+e)。这是有意的取舍：前驱查询是低频操作（人工查询），而逆邻接表要给每条边多一份存储。**报告里必须写 O(n+e)，不能写 O(1) 或 O(indeg)**，否则与代码不符——这是答辩容易被追问的点（"那你为什么不做逆邻接表"→ 答：两文件存储 O(n+e) 已够用，加了逆表要 4n+2e 且删边要双份维护，收益不足）。
- **区间查询**（第 69–75 行）：判断 `start<end && finish>begin`，即半开区间 `[begin,end)` 与任务区间的**相交**测试，扫全部 n 行，O(n)。注意判据不能写成 `start>=begin && finish<=end`——那是"完全包含"，会漏掉跨区间的长任务。
- **等待排名**：`sortByWait` 归并排序 O(n log n)，见上。

---

## 12. 独立校验器：为什么它是算法的一部分

```cpp
// src/services/src/ResultValidator.cpp
8: bool validateResult(const TaskGraph& g,const AdvancedResult& a,std::string& error) {
11:     if(!s.valid||n<=0||s.count!=n||m<1||m>8||!s.rows||!a.cpu) return fail("Invalid result shape");  // 形状与范围检查
12:     if(a.policy!=Policy::Priority&&a.policy!=Policy::FIFO&&a.policy!=Policy::Shortest&&a.policy!=Policy::Critical) return fail("Unknown policy");
13:     std::vector<Time> finish(n,-1),release(n,0),rank(n,0);
14:     Time work=0;for(int u=0;u<n;++u) work+=g.task(u).duration;  // 总工作量当时间上界
15:     for(int i=0;i<n;++i) {
16:         const auto& r=s.rows[i];const int u=r.vertex,k=a.cpu[i];
17:         if(u<0||u>=n||k<0||k>=m) return fail("Out-of-range task or CPU");  // 编号或 CPU 越界
18:         if(finish[u]>=0) return fail("Duplicate task: "+g.task(u).id);  // 同一任务重复出现
19:         if(r.start<0||r.finish>work||r.finish<r.start||r.finish-r.start!=g.task(u).duration) return fail("Invalid duration: "+g.task(u).id);
20:         finish[u]=r.finish;  // 记下完成时刻
21:     }
23:     for(int u=0;u<n;++u) for(int e=g.firstEdge(u);e!=-1;e=g.nextEdge(e)) {
24:         int v=g.edgeTo(e);release[v]=std::max(release[v],finish[u]);  // 取所有前驱的最晚完成
25:     }
26:     for(int i=0;i<n;++i) {const auto& r=s.rows[i];if(r.ready!=release[r.vertex]||r.start<r.ready) return fail("Dependency or ready time: "+g.task(r.vertex).id);}
```

它不是"再跑一遍调度器"，而是用**完全不同的实现路径**（`std::set` 作为就绪集合、先算全部 release 时刻再排序重放）去验证不变量：

1. **形状**（第 11 行，ResultValidator.cpp）：行数 = 顶点数、CPU 数在 1..8、指针非空。
2. **唯一性与时长**（第 17–20 行）：任务不重复、CPU 下标合法、`finish-start == duration`、`finish ≤ 总工作量`（上界合理性，任何合法调度都不可能晚于 ∑w）。
3. **依赖与 ready**（第 23–26 行）：从提交结果**独立重算** `release[v] = max{finish[u] | u→v}`，再要求提交的 `r.ready` 与之**逐项相等**、且 `start ≥ ready`。这一步同时证明了三件事：没有任务早于前驱完成就开始；`ready` 的语义没被篡改；**有正工期的图不可能含环**（环会导致某个 `finish` 必须严格小于自己）。
4. **派发策略与无空转**（第 53–58 行）：重放时按 `key` 取最小者，要求它与提交的第 `row` 行**任务、CPU、开始时刻都一致**，否则报 `Dispatch policy/CPU order or unnecessary idle time`。这条最强：它同时验证了比较器语义、同键裁决顺序、以及"有空闲机器且队列非空时必须立即派发"。
5. **统计一致性**（第 64–65 行）：`makespan = max end[k]`、`totalWait`、`peak` 全部独立重算后逐项相等。

几个值得讲透的实现细节：

- **第 30–32 行**（ResultValidator.cpp）：`Critical` 策略需要 `rank`，校验器**不复用** `bottomRanks`，而是先按 `finish` 降序排序，再在排好的序上做同样的 DP。为什么合法：若 `u→v` 则 `finish[v] > finish[u]`（正工期），所以 `finish` 降序就是一个**拓扑序的逆序**，在其上做逆拓扑 DP 正确。这等于用"调度结果自身的时间关系"重建了拓扑序，与生产代码的"Kahn 拓扑序"是两条独立路径。
- **第 34–41 行 `key`**：把四种策略统一成"最小键优先"，`Critical` 用 `-rank[u]`（取负后最小的就是 rank 最大的），与 `ReadyOrder::better` 的 `rank[a]>rank[b]` 等价。
- **第 44–45 行**：先按 `(release, vertex)` 排序，再用游标 `nextRelease` 把"当前时刻已就绪"的任务塞进 `pending`。相比每轮扫全表 O(n)，这是 O(n log n + n log n) 的整体排序，也是注释里说的性能改进点。
- **第 46 行 `std::set<pair<Time,int>>`**：`pair` 的字典序天然实现"键相同则顶点下标小者优先"，与 `better` 的第 18 行（ReadyOrder.cpp）兜底完全一致；`set` 的 `begin()` 就是最优元素（O(1) 读、O(log n) 删）。
- **第 49 行 `<= now`**：就绪时刻恰为 `now` 的任务也要参与本轮派发 —— 与 `simulate` 的"批量完成后立即派发"语义对齐。若写成 `< now`，边界任务会被推迟一轮，校验器就会误报。

复杂度 O((n+e) + n log n)。它被调用的位置：`src/services/src/PolicyReview.cpp:29`（四种策略逐一校验）、`src/io/src/ExportBundle.cpp:69`（导出前置校验）、以及测试里的规模化回归。

---

## 13. 复杂度总表

| 算法 | 时间 | 空间 | 关键前提 |
|---|---|---|---|
| 建图（含编号索引） | 期望 O(n+e)，最坏 O(n²)（同源出边重复检查） | O(n+e) | 容量预分配、哈希装载 ≤ 0.5 |
| Kahn 拓扑 | O(n+e) | O(n) | 入度副本、每顶点入队一次 |
| 环还原 | O(n+e) | O(n) | 迭代 DFS，防爆栈 |
| 有序表调度 | O(n + e + n·peak)，最坏 O(n²) | O(n) | push O(r)、pop O(1) |
| 堆调度 | O((n+e) + n log peak) | O(n) | 全序比较器 |
| AOE 关键路径 | O(n+e) | O(n+e)（3n+e 弧） | 拆点 2n+2、复用拓扑序 |
| 尾秩 DP | O(n+e) | O(n) | 逆拓扑序 |
| 多处理器模拟 | O(n + e + n log n)（堆）/ O(n+e+n·peak)（表） | O(n) | 批量完成再派发、m≤8 |
| 归并排序 | O(n log n) | O(n) | 稳定、索引排序 |
| 独立校验 | O(n log n + e) | O(n) | 不同实现路径 |

---

## 14. 陷阱清单（每条都对应代码里的某个具体写法）

1. **在图上原地减入度** → 一次运行后图不可复用。代码用 `degree[]` 副本（`TopologicalSort.cpp:7`、`PriorityScheduler.cpp:8`、`src/algorithms/src/AdvancedScheduler.cpp:42`）。
2. **拓扑序 = 执行顺序** → 违反 P3 要求。代码把"合法性"（入度归零才入就绪表）与"取出顺序"（优先级）分开（§5.2）。
3. **边完成边派发** → 结果依赖机器编号、出现假并行。代码强制"批量完成再派发"（`src/algorithms/src/AdvancedScheduler.cpp:89`）。
4. **用 `v1` 代表空闲** → 顶点 0 与 -1 混淆。代码用 `-1`（`running[k]=-1`、`firstEdge` 返回 -1、`Edge.next` 默认 -1）。
5. **哈希槽存 0 表示空** → 顶点下标 0 无法表示。代码存 `index+1`（`src/structures/src/TaskGraph.cpp:40`）。
6. **有序表插入用 `>=`** → 同优先级顺序被破坏、与堆不一致。代码用一个严格全序 `better` 让插入位置唯一（`src/structures/src/ReadyOrder.cpp:18`）。
7. **比较键随等待时间变化** → 堆与有序表结果分叉。代码把键固定在入队时刻（`src/structures/include/ReadyOrder.h:8` 注释、§7）。
8. **AOE 用点权不拆点** → 无法算 ES/LS。代码拆成 `2i / 2i+1` 带权边（`src/algorithms/src/AdvancedScheduler.cpp:137`）。
9. **AOE 不统一源汇** → 多起点图 `ve[sink]` 未定义。代码加超级源汇（138、140 行，AdvancedScheduler.cpp）。
10. **LS 用 `vl[2i]`** → 少减一个工期。代码用 `vl[2i+1]-duration`（184 行，AdvancedScheduler.cpp）。
11. **`3n+e` 上界算错或用 `int` 溢出** → 分配不足后越界。代码先做溢出检查再分配（120 行，AdvancedScheduler.cpp）。
12. **归并相等时取右侧** → 排序不稳定，等待并列的输入顺序被打乱。代码 `before(a[j],a[i])` 相等取左（`PriorityScheduler.cpp:31`）。
13. **递归 DFS 找环** → 万级长链爆栈。代码用显式栈（`src/algorithms/src/CyclePath.cpp:7`）。
14. **只看 pop 耗时评价堆/表** → 得出反向结论。必须同时报完整调度耗时与 peak（§6.3 表格）。

---

## 15. 答辩速用（对题目第 7、10 节）

### 15.1 复杂度分析清单（题目第 7 节要求的 4 项，符号 n / e / r）

记 n = 任务数（顶点数），e = 依赖边数，r = 就绪集合大小（峰值记 r_max）。

| 分析对象 | 时间 | 空间 | 推导依据（不能只抄结论） |
|---|---|---|---|
| 读入数据与建图 | 期望 O(n+e)（出度有界的图上）；星形最坏 O(n²) | O(n+e) | 每条任务行 O(1) 校验 + 哈希插入；每条依赖行做 2 次编号查找（期望 O(1)）与 1 次头插 O(1)，另加一次同源出边重复检查 O(outdeg)；顶点 1 份、边 1 条 2 个 int ⇒ O(n+e) |
| Kahn 拓扑排序 | O(n+e) | O(n) | 每个顶点入队/出队各一次（n），每条边只在源点弹出时被扫一次（e）；入度副本 + 队列 + 输出数组各 n |
| 有序线性表调度 | O(n + e + n·r)，最坏 O(n²) | O(n) | n 次取出各 O(1)；n 次有序插入，第 k 次最坏搬移当前表长 ⇒ Σ ≤ n·r_max；边的扫描 O(e)。**与堆方案对比**：堆把插入降到 O(log r)，整体 O(n + e + n log r)，但取出不再是 O(1) |
| 时序输出与统计排序 | 输出 O(n)；排序 O(n log n) | O(n) | 每行常数时间输出；等待排名用自实现稳定归并，T(n)=2T(n/2)+O(n) ⇒ O(n log n)，需 n 个 int 缓冲 |

### 15.2 答辩演示第 2 问：环检测的判定依据

判定依据一句话：**Kahn 输出的顶点数 `count` 小于 `n` ⟺ 有环**。理由是环上每个顶点至少有一个环内前驱，任何时候都进不了就绪队列，因此不可能被弹出（`TopologicalSort.cpp:17` 的 `r.acyclic = (r.count == n)`）。

实跑证据（`data/normal/tasks.csv` + `data/invalid/cycle_deps.csv`，后者在末尾追加了 `J15,J01` 闭合）：

```
J15 indegree=1 -> J01
Cycle detected: scheduling rejected
Cycle path: J01 J04 J08 J11 J13 J14 J15 J01
```

注意环路径是 **`J01→J04→J08→J11→J13→J14→J15→J01`**，而不是直觉上的最短环 `J01→J03→J06→J09→J12→J14→J15→J01`。原因在 §4 与 §1.2：三色 DFS 遇到第一个回边就返回，而邻接表是头插、后继遍历顺序与原 CSV 相反，所以 DFS 先走 `J04` 而不是 `J03`。**这一点必须能解释**，否则会被问"为什么你找出来的环和我在文件里看到的不一样"——答案是：**有环时有环路径不唯一，程序返回的是"存在性证明"，不是最小环**。

### 15.3 答辩演示第 3 问：把 J03 优先级改成 1，工期变不变

**串行（M3/M4）：总工期不变，只有等待分布变。** 实测（把 `J03,示意任务03,6,3` 改成 `...,6,1`）：

| | 执行顺序（前 6 个） | makespan | totalWait | peak |
|---|---|---|---|---|
| 原 J03 p=3 | J01 J02 J04 **J03** J07 J06 | 64 | 61 | 3 |
| 改 J03 p=1 | J01 J02 **J03** J04 J07 J06 | **64** | **62** | 3 |

原因：单资源、无外部释放时刻、无空转约束下，**makespan 恒等于 Σduration**（§5.2 第 16 行），优先级只改变"谁先谁后"。J03 提前后自己 waiting 8→3，但 J04 被推后 waiting 0→6，总和反而 +1。这是答辩里能体现"你真的想清楚了"的回答。

**并行（E3）：本例 makespan 仍是 39**，但 totalWait 3→4、peak 2→3、执行顺序改变（J03 上 CPU1 [4,10]，J04 改到 CPU2 [5,10]）。也就是说：**换优先级不保证缩短工期**，只有把任务压到关键链上才有用 —— 这正是 §9 里 `FIFO`/`Critical` 达到下界 36、而 `Priority` 只有 39 的原因。

### 15.4 答辩演示第 4 问：Kahn 的复杂度为什么是 O(n+e)

三句话讲完：
1. **每个顶点只入队一次**：只有入度被减到 0 才入队，而入度只减不增，队列容量 n 足够（`CircularQueue q(n)`），入队 + 出队共 O(n)；
2. **每条边只被访问一次**：边 (u,v) 只在"u 被弹出"时通过 `nextEdge` 链被扫一次，邻接表下所有边恰好一遍 ⇒ O(e)；
3. **不存在对编号/顶点的额外查找**：入度直接读 `inDegree`（O(1) 数组下标），因此总 O(n+e)，辅助空间 O(n)（入度副本、队列、输出）。

### 15.5 数据结构选择依据（报告第 3 章可直接用）

- **邻接表而非邻接矩阵**：图为稀疏（15 顶点 / 23 边，1 万顶点时边约 1–3 万），矩阵 O(n²) 存储且"某任务的后继"要扫 n 列；邻接表 O(n+e) 存储、后继遍历 O(outdeg)，正好匹配"拓扑排序逐边递减入度"的访问模式。
- **入度单独存字段而不是每次数边**：建图时 O(1) 增量维护（`addDependency` 第 47 行，TaskGraph.cpp），Kahn 与调度各读一份副本，避免每次 O(e) 重算。
- **就绪集合用有序线性表而非堆（M3 必做项）**：题目要求体会"有序插入 + 取最值 O(1)"的取舍；r 在本数据下只有 3，堆的对数优势体现不出来（§6.3 实测 chain 形峰值 1 时堆反而更慢）。E1 再把堆补上做对照。
- **固定数组 + 容量预分配而非动态扩容**：容量在文件读入时已确定（顶点数 = 任务行数、边数 = 依赖行数），`unique_ptr<T[]>` 一次分配，插入严格 O(1)，也让"失败不破坏旧图"的事务式载入（先建新图再 `swap`）变得简单。
