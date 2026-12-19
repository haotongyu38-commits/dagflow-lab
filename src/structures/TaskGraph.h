#pragma once
#include <memory>
#include <stdexcept>
#include <string>

namespace dagflow {
struct Task { std::string id, name; int duration = 0, priority = 0; };
struct Edge { int to = -1, next = -1; };  // next 为同源下一条边
class TaskGraph {
    struct Vertex { Task task; int head = -1, degree = 0; };  // 出边表头与入度
    std::unique_ptr<Vertex[]> vertices_;
    std::unique_ptr<Edge[]> edges_;
    int n_ = 0, e_ = 0, vc_ = 0, ec_ = 0;  // 现有数与容量
    // 开放寻址线性探测的 id 索引，槽里存"下标+1"，0 表示空槽
    std::unique_ptr<int[]> ids_;
    std::size_t idCapacity_ = 0;
    std::size_t idSlot(const std::string& id) const;  // 定位 id 所在槽位
    void checkVertex(int i) const { if (i < 0 || i >= n_) throw std::out_of_range("vertex index"); }
    void checkEdge(int i) const { if (i < 0 || i >= e_) throw std::out_of_range("edge index"); }
public:
    TaskGraph() = default;
    TaskGraph(int vertices, int edges);  // 按容量预分配，id 表取顶点数两倍
    TaskGraph(TaskGraph&& other) noexcept;
    TaskGraph& operator=(TaskGraph&& other) noexcept;
    void swap(TaskGraph& other) noexcept;  // 整体交换，用于事务式替换图
    int vertexCount() const noexcept { return n_; }
    int edgeCount() const noexcept { return e_; }
    int findTask(const std::string& id) const;  // 查不到返回 -1
    const Task& task(int i) const { checkVertex(i); return vertices_[i].task; }
    int inDegree(int i) const { checkVertex(i); return vertices_[i].degree; }
    int firstEdge(int i) const { checkVertex(i); return vertices_[i].head; }
    int nextEdge(int i) const { checkEdge(i); return edges_[i].next; }
    int edgeTo(int i) const { checkEdge(i); return edges_[i].to; }
    bool addTask(const Task& t);  // 值域非法或 id 重复返回 false
    bool addDependency(int from, int to);  // 重复边或被引用者不存在返回 false
};
}
