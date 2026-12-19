#include "algorithms/AdvancedScheduler.h"
#include "io/TaskLoader.h"
#include <fstream>
#include <iostream>
#include <vector>
using namespace dagflow;
int main(int argc,char** argv) {
    if(argc!=2) return 1;  // 缺测试数据目录
    std::string root=std::string(argv[1])+"/",err;TaskGraph g;
    auto load=[&](const char* t,const char* d){std::ifstream a(root+t),b(root+d);return a&&b&&loadTasks(a,b,g,err);};
    if(!load("normal/tasks.csv","normal/deps.csv")) return 2;  // 读入正式示意数据
    auto serial=prioritySchedule(g);auto h=advancedSchedule(g,1);auto l=advancedSchedule(g,1,false);
    if(!h.schedule.valid||!l.schedule.valid||h.schedule.makespan!=64||h.schedule.totalWait!=61||h.schedule.peak!=3) return 3;  // 工期64、等待61、峰值3
    for(int i=0;i<15;++i) for(const auto* x:{&h.schedule,&l.schedule}) {const auto& a=x->rows[i];const auto& b=serial.rows[i];if(a.vertex!=b.vertex||a.ready!=b.ready||a.start!=b.start||a.finish!=b.finish) return 4;}
    auto c=criticalPath(g);if(!c.valid||c.duration!=36||c.criticalCount!=7||c.pathCount!=7) return 5;  // 关键路径工期 36
    const int path[]={0,2,5,8,11,13,14};for(int i=0;i<7;++i) if(c.path[i]!=path[i]) return 6;  // 锁定关键路径本身
    const Time es[]={0,0,4,4,3,10,10,9,18,18,13,24,23,31,34};
    for(int i=0;i<15;++i) if(c.earliest[i]!=es[i]||c.latest[i]<es[i]) return 7;  // 最早开始与余量非负
    for(int m:{2,3,8}) {
        auto a=advancedSchedule(g,m);const auto& s=a.schedule;
        if(!s.valid||s.count!=15||s.makespan!=(m==2?39:36)||s.totalWait!=(m==2?3:0)) return 8;  // 台数够时等于关键路径
        std::vector<Time> finish(15,-1),end(m,0),ready(15,0);
        for(int i=0;i<s.count;++i) {const auto& r=s.rows[i];int u=r.vertex,k=a.cpu[i];if(u<0||u>=15||k<0||k>=m||finish[u]!=-1||r.start<end[k]||r.finish-r.start!=g.task(u).duration) return 9;finish[u]=r.finish;end[k]=r.finish;}
        for(int u=0;u<15;++u) for(int e=g.firstEdge(u);e!=-1;e=g.nextEdge(e)) {int v=g.edgeTo(e);if(finish[u]>ready[v]) ready[v]=finish[u];}
        for(int i=0;i<s.count;++i) {const auto& r=s.rows[i];if(r.ready!=ready[r.vertex]||r.start<r.ready) return 10;}  // 不许早于就绪开工
    }
    if(!load("normal/tasks.csv","invalid/cycle_deps.csv")||criticalPath(g).valid||advancedSchedule(g,2).schedule.valid) return 11;  // 含环图禁止调度
    if(!load("boundary/tasks.csv","boundary/deps.csv")||criticalPath(g).duration!=5||advancedSchedule(g,2).schedule.makespan!=5) return 12;
    TaskGraph tie(5,3);for(int i=0;i<5;++i) tie.addTask({std::to_string(i),"task",2,i<2?1:(i==4?1:2)});  // 0、1 同时完成
    tie.addDependency(0,2);tie.addDependency(1,3);tie.addDependency(1,4);
    auto a=advancedSchedule(tie,2);if(!a.schedule.valid||a.schedule.rows[2].vertex!=4||a.schedule.rows[3].vertex!=2) return 13;  // 任务4先于任务2
    if(advancedSchedule(tie,0).schedule.valid||advancedSchedule(tie,9).schedule.valid) return 14;  // 台数只许 1..8
    std::cout<<"P4 heap equivalence, AOE, parallel and simultaneous completion tests passed\n";
}
