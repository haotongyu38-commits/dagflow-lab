#pragma once
#include "structures/TaskGraph.h"
#include <vector>
namespace dagflow {
// Iterative DFS avoids stack overflow on long chains. Repeats the first vertex at the end.
inline std::vector<int> cyclePath(const TaskGraph& g) {
    const int n=g.vertexCount();
    struct Frame {int u,edge;};
    std::vector<unsigned char> color(n,0);std::vector<int> position(n,-1);std::vector<Frame> stack;
    for(int root=0;root<n;++root) {
        if(color[root]) continue;
        color[root]=1;position[root]=0;stack.push_back({root,g.firstEdge(root)});
        while(!stack.empty()) {
            auto& f=stack.back();
            if(f.edge==-1) {color[f.u]=2;position[f.u]=-1;stack.pop_back();continue;}
            const int v=g.edgeTo(f.edge);f.edge=g.nextEdge(f.edge);
            if(color[v]==1) {
                std::vector<int> path;for(std::size_t i=static_cast<std::size_t>(position[v]);i<stack.size();++i) path.push_back(stack[i].u);
                path.push_back(v);return path;
            }
            if(!color[v]) {color[v]=1;position[v]=static_cast<int>(stack.size());stack.push_back({v,g.firstEdge(v)});}
        }
    }
    return {};
}
}
