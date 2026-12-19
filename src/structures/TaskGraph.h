#pragma once
#include <memory>
#include "model/TextValidation.h"
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>

namespace dagflow {
struct Task { std::string id, name; int duration = 0, priority = 0; };
struct Edge { int to = -1, next = -1; };  // next 为同源下一条边
class TaskGraph {
    struct Vertex { Task task; int head = -1, degree = 0; };  // 出边表头与入度
    std::unique_ptr<Vertex[]> vertices_;
    std::unique_ptr<Edge[]> edges_;
    int n_ = 0, e_ = 0, vc_ = 0, ec_ = 0;  // 现有数与容量
    // Open addressing, linear probing, at most 50% occupied. Slots store index+1.
    std::unique_ptr<int[]> ids_;
    std::size_t idCapacity_ = 0;
    std::size_t idSlot(const std::string& id) const {
        std::uint64_t h = 14695981039346656037ULL;  // FNV-1a 初始常量
        for (unsigned char c : id) { h ^= c; h *= 1099511628211ULL; }  // 逐字符异或再乘质数
        std::size_t slot = static_cast<std::size_t>(h) & (idCapacity_-1);  // 取模定位起始槽
        while (ids_[slot] && vertices_[ids_[slot]-1].task.id != id)  // 线性探测找空槽或自身
            slot = (slot+1) & (idCapacity_-1);
        return slot;
    }
    void checkVertex(int i) const { if (i < 0 || i >= n_) throw std::out_of_range("vertex index"); }
    void checkEdge(int i) const { if (i < 0 || i >= e_) throw std::out_of_range("edge index"); }
public:
    TaskGraph() = default;
    TaskGraph(int vertices, int edges) {
        if (vertices < 0 || edges < 0) throw std::invalid_argument("negative capacity");
        vertices_ = std::make_unique<Vertex[]>(vertices);
        edges_ = std::make_unique<Edge[]>(edges);
        idCapacity_ = 1;
        const auto target = static_cast<std::size_t>(vertices)*2;  // 容量取顶点数两倍
        while (idCapacity_ < target) {
            if (idCapacity_ > std::numeric_limits<std::size_t>::max()/2) throw std::length_error("ID index too large");
            idCapacity_ *= 2;
        }
        ids_ = std::make_unique<int[]>(idCapacity_);  // 槽里存下标+1，0 表示空
        vc_ = vertices; ec_ = edges;
    }
    TaskGraph(TaskGraph&& other) noexcept { swap(other); }
    TaskGraph& operator=(TaskGraph&& other) noexcept { if (this != &other) { TaskGraph tmp(std::move(other)); swap(tmp); } return *this; }
    void swap(TaskGraph& other) noexcept {
        using std::swap; swap(vertices_, other.vertices_); swap(edges_, other.edges_);
        swap(ids_, other.ids_); swap(idCapacity_, other.idCapacity_);
        swap(n_, other.n_); swap(e_, other.e_); swap(vc_, other.vc_); swap(ec_, other.ec_);
    }
    int vertexCount() const noexcept { return n_; }
    int edgeCount() const noexcept { return e_; }
    int findTask(const std::string& id) const { return idCapacity_ ? ids_[idSlot(id)]-1 : -1; }  // 未建表或空槽返回 -1
    const Task& task(int i) const { checkVertex(i); return vertices_[i].task; }
    int inDegree(int i) const { checkVertex(i); return vertices_[i].degree; }
    int firstEdge(int i) const { checkVertex(i); return vertices_[i].head; }
    int nextEdge(int i) const { checkEdge(i); return edges_[i].next; }
    int edgeTo(int i) const { checkEdge(i); return edges_[i].to; }
    bool addTask(const Task& t) {
        if (n_ == vc_ || !validTaskText(t.id) || !validTaskText(t.name) || t.duration < 1 || t.duration > 20 || t.priority < 1 || t.priority > 10 || findTask(t.id) != -1) return false;
        const auto slot = idSlot(t.id);
        vertices_[n_].task = t; ids_[slot] = ++n_; return true;  // 存任务并写入下标+1
    }
    bool addDependency(int from, int to) {
        checkVertex(from); checkVertex(to);
        if (e_ == ec_) return false;
        for (int i=firstEdge(from); i!=-1; i=nextEdge(i)) if (edgeTo(i)==to) return false;  // 重复边直接拒绝
        edges_[e_] = {to, vertices_[from].head}; vertices_[from].head = e_++;  // 头插法建边，接到原表头
        ++vertices_[to].degree; return true;  // 后继入度加一
    }
};
}
