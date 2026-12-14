#pragma once
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

namespace dagflow {
struct Task { std::string id, name; int duration = 0, priority = 0; };
struct Edge { int to = -1, next = -1; };
class TaskGraph {
    struct Vertex { Task task; int head = -1, degree = 0; };
    std::unique_ptr<Vertex[]> vertices_;
    std::unique_ptr<Edge[]> edges_;
    int n_ = 0, e_ = 0, vc_ = 0, ec_ = 0;
    void checkVertex(int i) const { if (i < 0 || i >= n_) throw std::out_of_range("vertex index"); }
    void checkEdge(int i) const { if (i < 0 || i >= e_) throw std::out_of_range("edge index"); }
public:
    TaskGraph() = default;
    TaskGraph(int vertices, int edges) {
        if (vertices < 0 || edges < 0) throw std::invalid_argument("negative capacity");
        vertices_ = std::make_unique<Vertex[]>(vertices);
        edges_ = std::make_unique<Edge[]>(edges);
        vc_ = vertices; ec_ = edges;
    }
    TaskGraph(TaskGraph&& other) noexcept { swap(other); }
    TaskGraph& operator=(TaskGraph&& other) noexcept { if (this != &other) { TaskGraph tmp(std::move(other)); swap(tmp); } return *this; }
    void swap(TaskGraph& other) noexcept {
        using std::swap; swap(vertices_, other.vertices_); swap(edges_, other.edges_);
        swap(n_, other.n_); swap(e_, other.e_); swap(vc_, other.vc_); swap(ec_, other.ec_);
    }
    int vertexCount() const noexcept { return n_; }
    int edgeCount() const noexcept { return e_; }
    int findTask(const std::string& id) const { for (int i=0;i<n_;++i) if (vertices_[i].task.id == id) return i; return -1; }
    const Task& task(int i) const { checkVertex(i); return vertices_[i].task; }
    int inDegree(int i) const { checkVertex(i); return vertices_[i].degree; }
    int firstEdge(int i) const { checkVertex(i); return vertices_[i].head; }
    int nextEdge(int i) const { checkEdge(i); return edges_[i].next; }
    int edgeTo(int i) const { checkEdge(i); return edges_[i].to; }
    bool addTask(const Task& t) {
        if (n_ == vc_ || t.id.empty() || t.name.empty() || t.duration < 1 || t.duration > 20 || t.priority < 1 || t.priority > 10 || findTask(t.id) != -1) return false;
        vertices_[n_].task = t; ++n_; return true;
    }
    bool addDependency(int from, int to) {
        checkVertex(from); checkVertex(to);
        if (e_ == ec_) return false;
        for (int i=firstEdge(from); i!=-1; i=nextEdge(i)) if (edgeTo(i)==to) return false;
        edges_[e_] = {to, vertices_[from].head}; vertices_[from].head = e_++;
        ++vertices_[to].degree; return true;
    }
};
}
