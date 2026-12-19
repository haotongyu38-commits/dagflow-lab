#include "TopologicalSort.h"
#include "structures/CircularQueue.h"
namespace dagflow {
TopologyResult topologicalSort(const TaskGraph& g) {
    const int n=g.vertexCount();
    TopologyResult r; r.order=std::make_unique<int[]>(n);  // 结果数组按出队顺序填
    auto degree=std::make_unique<int[]>(n);  // 入度副本，不改原图
    CircularQueue q(n);  // 自实现循环队列
    for(int i=0;i<n;++i) { degree[i]=g.inDegree(i); if(degree[i]==0) q.enqueue(i); }  // 零入度先入队
    int u;
    while(q.dequeue(u)) {  // 队列空即全部排完
        r.order[r.count++]=u;  // 出队即写入拓扑序
        for(int j=g.firstEdge(u);j!=-1;j=g.nextEdge(j)) {  // 遍历 u 的所有出边
            const int v=g.edgeTo(j); if(--degree[v]==0) q.enqueue(v);  // 入度降到 0 才入队
        }
    }
    r.acyclic=r.count==n; return r;  // 个数等于总数才算无环
}
}
