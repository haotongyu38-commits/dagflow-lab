#include "TopologicalSort.h"
#include "structures/CircularQueue.h"
namespace dagflow {
TopologyResult topologicalSort(const TaskGraph& g) {
    const int n=g.vertexCount();
    TopologyResult r; r.order=std::make_unique<int[]>(n);
    auto degree=std::make_unique<int[]>(n);
    CircularQueue q(n);
    for(int i=0;i<n;++i) { degree[i]=g.inDegree(i); if(degree[i]==0) q.enqueue(i); }
    int u;
    while(q.dequeue(u)) {
        r.order[r.count++]=u;
        for(int j=g.firstEdge(u);j!=-1;j=g.nextEdge(j)) {
            const int v=g.edgeTo(j); if(--degree[v]==0) q.enqueue(v);
        }
    }
    r.acyclic=r.count==n; return r;
}
}
