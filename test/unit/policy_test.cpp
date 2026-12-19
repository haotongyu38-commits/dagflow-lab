#include "services/ResultValidator.h"
#include "algorithms/CyclePath.h"
#include <random>
#include <iostream>
using namespace dagflow;
int main() {
    std::mt19937 rng(20261214);  // 固定随机种子
    int verified=0;
    for(int trial=0;trial<60;++trial) {  // 60 组随机 DAG
        int n=1+static_cast<int>(rng()%35);TaskGraph g(n,n*(n-1)/2);
        for(int i=0;i<n;++i) if(!g.addTask({std::to_string(i),"task",1+static_cast<int>(rng()%20),1+static_cast<int>(rng()%10)})) return 1;
        for(int u=0;u<n;++u) for(int v=u+1;v<n;++v) if(rng()%5==0&&!g.addDependency(u,v)) return 2;
        if(!cyclePath(g).empty()) return 3;  // 随机图必须无环
        auto c=criticalPath(g);auto rank=bottomRanks(g);Time maxRank=0,work=0;
        for(int i=0;i<n;++i) {maxRank=std::max(maxRank,rank[i]);work+=g.task(i).duration;}
        if(!c.valid||maxRank!=c.duration) return 4;  // 关键路径等于最大逆序秩
        for(int m:{1,2,3,8}) for(auto p:{Policy::Priority,Policy::FIFO,Policy::Shortest,Policy::Critical}) {
            auto h=advancedSchedule(g,m,true,false,p),l=advancedSchedule(g,m,false,false,p);std::string error;
            for(const auto* a:{&h,&l}) {  // 堆与有序表都要校验
                if(!validateResult(g,*a,error)) {std::cerr<<trial<<' '<<m<<' '<<policyName(p)<<' '<<error<<'\n';return 5;}  // 独立校验须通过
                if(a->schedule.makespan<std::max(c.duration,(work+m-1)/m)) return 6;  // 工期下界不可违反
                ++verified;
            }
            for(int i=0;i<n;++i) {const auto& a=h.schedule.rows[i];const auto& b=l.schedule.rows[i];if(a.vertex!=b.vertex||a.start!=b.start||h.cpu[i]!=l.cpu[i]) return 7;}
            if(h.schedule.totalWait!=l.schedule.totalWait||h.schedule.peak!=l.schedule.peak) return 8;  // 两容器统计须一致
            h.schedule.totalWait++;if(validateResult(g,h,error)) return 9;h.schedule.totalWait--;  // 篡改总等待须被发现
            h.cpu[0]=m;if(validateResult(g,h,error)) return 10;  // 非法处理器号须被发现
        }
    }
    TaskGraph cycle(4,4);for(int i=0;i<4;++i) cycle.addTask({std::to_string(i),"x",1,1});  // 手工构造含环图
    cycle.addDependency(0,1);cycle.addDependency(1,2);cycle.addDependency(2,1);cycle.addDependency(2,3);
    auto path=cyclePath(cycle);if(path.size()!=3||path.front()!=path.back()||path.front()!=1) return 11;  // 环路径首尾相接
    for(auto p:{Policy::Priority,Policy::FIFO,Policy::Shortest,Policy::Critical}) if(advancedSchedule(cycle,2,true,false,p).schedule.valid) return 12;
    TaskGraph self(1,1);self.addTask({"x","x",1,1});self.addDependency(0,0);auto loop=cyclePath(self);if(loop.size()!=2||loop[0]!=0||loop[1]!=0) return 13;
    TaskGraph choices(3,0);choices.addTask({"A","a",10,1});choices.addTask({"B","b",1,2});choices.addTask({"C","c",2,3});  // 三任务无依赖样例
    auto bad=advancedSchedule(choices,1,true,false,Policy::Shortest);bad.policy=Policy::Priority;std::string err;  // 改策略标签后不再合法
    if(validateResult(choices,bad,err)) return 14;  // 策略不一致须拒绝
    std::cout<<verified<<" random DAG schedules validated; mutation and cycle checks passed\n";
}
