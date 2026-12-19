#include "algorithms/TopologicalSort.h"
#include "structures/CircularQueue.h"
#include "io/TaskLoader.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>
using namespace dagflow;
int main(int argc,char** argv) {
    if(argc!=2) return 1;  // 需要数据目录参数
    CircularQueue q(2); int x=-1;  // 容量为 2 的循环队列
    if(q.dequeue(x)||!q.enqueue(10)||!q.enqueue(20)||q.enqueue(30)||!q.dequeue(x)||x!=10||!q.enqueue(30)||!q.dequeue(x)||x!=20||!q.dequeue(x)||x!=30||!q.empty()) return 2;
    CircularQueue zero(0); if(zero.enqueue(1)||zero.dequeue(x)) return 3;  // 零容量队列须拒绝入队
    const std::string root=std::string(argv[1])+"/"; TaskGraph g; std::string err;
    auto load=[&](const std::string& t,const std::string& d){std::ifstream a(root+t),b(root+d); return a&&b&&loadTasks(a,b,g,err);};
    if(!load("normal/tasks.csv","normal/deps.csv")) return 4;  // 正常数据应读入成功
    auto verify=[&](){auto r=topologicalSort(g); const int n=g.vertexCount(); if(!r.acyclic||r.count!=n) return false; std::vector<int> pos(n,-1); for(int i=0;i<n;++i){int v=r.order[i]; if(v<0||v>=n||pos[v]!=-1) return false; pos[v]=i;} for(int i=0;i<n;++i) for(int j=g.firstEdge(i);j!=-1;j=g.nextEdge(j)) if(pos[i]>=pos[g.edgeTo(j)]) return false; return true;};
    if(!verify()||!verify()||g.inDegree(11)!=3) return 5;  // 反复排序不改入度
    if(!load("normal/tasks.csv","invalid/cycle_deps.csv")) return 6;  // 载入含环数据
    auto cyclic=topologicalSort(g); if(cyclic.acyclic||cyclic.count>=g.vertexCount()) return 7;  // 含环图须判为有环
    if(!load("boundary/tasks.csv","boundary/deps.csv")||!verify()) return 8;  // 单顶点图也可排序
    std::istringstream t("id,name,duration,priority\nA,a,1,1\nB,b,2,2\nC,c,3,3\n"),d("from,to\nA,A\n");  // 含自环的依赖
    if(!loadTasks(t,d,g,err)) return 9;  // 自环仍允许建图
    auto self=topologicalSort(g); if(self.acyclic||self.count!=2) return 10;  // 自环须被判为有环
    std::istringstream t2("id,name,duration,priority\nA,a,1,1\nB,b,2,2\nC,c,3,3\n"),d2("from,to\n");  // 无依赖的图
    if(!loadTasks(t2,d2,g,err)||!verify()) return 11;  // 无环图排序结果有序
    std::cout<<"P2 queue, DAG, cycle, self-loop and repeated-sort tests passed\n";
}
