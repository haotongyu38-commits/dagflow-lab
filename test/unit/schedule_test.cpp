#include "algorithms/PriorityScheduler.h"
#include "io/TaskLoader.h"
#include <fstream>
#include <sstream>
#include <iostream>
using namespace dagflow;
int main(int argc,char** argv) {
    if(argc!=2) return 1;  // 需要数据目录参数
    std::string root=std::string(argv[1])+"/",error; TaskGraph g;
    auto load=[&](const char* t,const char* d){std::ifstream a(root+t),b(root+d); return a&&b&&loadTasks(a,b,g,error);};
    if(!load("normal/tasks.csv","normal/deps.csv")) return 2;  // 正常数据应读入成功
    auto s=prioritySchedule(g);  // 执行优先级调度
    const int order[]={0,1,3,2,6,5,8,9,4,7,10,11,12,13,14};  // 期望执行顺序
    const Time ready[]={0,0,7,4,18,18,29,29,7,42,46,48,48,59,62};  // 期望就绪时刻
    const Time starts[]={0,4,7,12,18,21,29,35,40,42,46,48,55,59,62};  // 期望开工时刻
    if(!s.valid || s.count!=15 || s.makespan!=64 || s.totalWait!=61 || s.peak!=3) return 3;  // 汇总统计须匹配
    for(int i=0;i<15;++i) {const auto& r=s.rows[i]; if(r.vertex!=order[i]||r.ready!=ready[i]||r.start!=starts[i]||r.finish!=r.start+g.task(r.vertex).duration) return 4;}
    auto ranking=sortByWait(s); const int first[]={4,2,12,9,1,5};  // 按等待时间降序排名
    for(int i=0;i<6;++i) if(s.rows[ranking[i]].vertex!=first[i]) return 5;  // 等待最久的前六名
    for(int i=1;i<15;++i) {const auto& a=s.rows[ranking[i-1]];const auto& b=s.rows[ranking[i]];if(a.wait()<b.wait()||(a.wait()==b.wait()&&a.vertex>b.vertex)) return 6;}
    std::ostringstream query,interval,saved;
    printTaskQuery(query,g,s,"J12"); if(query.str().find("Predecessors: J09 J10 J11")==std::string::npos) return 7;  // 前驱查询输出正确
    printInterval(interval,g,s,4,7); if(interval.str().find("J02")==std::string::npos||interval.str().find("J01")!=std::string::npos||interval.str().find("J04")!=std::string::npos) return 8;
    if(!saveSchedule(saved,g,s)||saved.str().find("makespan,64")==std::string::npos) return 9;  // 导出应含工期字段
    auto again=prioritySchedule(g); if(again.totalWait!=61||g.inDegree(11)!=3) return 10;  // 重跑不改原图入度
    if(!load("normal/tasks.csv","invalid/cycle_deps.csv")||prioritySchedule(g).valid) return 11;  // 含环图禁止调度
    if(!load("boundary/tasks.csv","boundary/deps.csv")) return 12;  // 单任务边界数据
    auto single=prioritySchedule(g); if(!single.valid||single.count!=1||single.makespan!=5||single.totalWait!=0||single.peak!=1) return 13;
    TaskGraph partial(3,1); partial.addTask({"A","a",1,1});partial.addTask({"B","b",1,1});partial.addTask({"C","c",1,1});partial.addDependency(0,0);
    auto rejected=prioritySchedule(partial); if(rejected.valid||rejected.count!=0) return 14;  // 自环图调度应被拒绝
    std::cout<<"P3 schedule, waits, ranking, query, interval, export and cycle tests passed\n";
}
