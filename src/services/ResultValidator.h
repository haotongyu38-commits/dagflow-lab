#pragma once
#include "algorithms/AdvancedScheduler.h"
#include <algorithm>
#include <vector>
#include <set>
#include <numeric>
namespace dagflow {
// Independent event replay using release-time order and an auxiliary STL set.
// Does not use the production ready queues or scheduler. O(e+n log n) for m<=8.
inline bool validateResult(const TaskGraph& g,const AdvancedResult& a,std::string& error) {
    auto fail=[&](const std::string& why){error=why;return false;};
    error.clear();const auto& s=a.schedule;const int n=g.vertexCount(),m=a.processors;  // 取出待校验信息
    if(!s.valid||n<=0||s.count!=n||m<1||m>8||!s.rows||!a.cpu) return fail("Invalid result shape");  // 形状与范围检查
    if(a.policy!=Policy::Priority&&a.policy!=Policy::FIFO&&a.policy!=Policy::Shortest&&a.policy!=Policy::Critical) return fail("Unknown policy");
    std::vector<Time> finish(n,-1),release(n,0),rank(n,0);
    Time work=0;for(int u=0;u<n;++u) work+=g.task(u).duration;  // 总工作量当时间上界
    for(int i=0;i<n;++i) {
        const auto& r=s.rows[i];const int u=r.vertex,k=a.cpu[i];
        if(u<0||u>=n||k<0||k>=m) return fail("Out-of-range task or CPU");  // 编号或 CPU 越界
        if(finish[u]>=0) return fail("Duplicate task: "+g.task(u).id);  // 同一任务重复出现
        if(r.start<0||r.finish>work||r.finish<r.start||r.finish-r.start!=g.task(u).duration) return fail("Invalid duration: "+g.task(u).id);
        finish[u]=r.finish;  // 记下完成时刻
    }
    // A valid positive-duration schedule cannot contain a directed cycle.
    for(int u=0;u<n;++u) for(int e=g.firstEdge(u);e!=-1;e=g.nextEdge(e)) {
        int v=g.edgeTo(e);release[v]=std::max(release[v],finish[u]);  // 取所有前驱的最晚完成
    }
    for(int i=0;i<n;++i) {const auto& r=s.rows[i];if(r.ready!=release[r.vertex]||r.start<r.ready) return fail("Dependency or ready time: "+g.task(r.vertex).id);}
    if(a.policy==Policy::Critical) {
        // Finish-time order is topological after dependency checks.
        // Use a separate ordering by finish time, not the scheduler rank routine.
        std::vector<int> order(n);for(int i=0;i<n;++i) order[i]=i;
        std::sort(order.begin(),order.end(),[&](int u,int v){return finish[u]>finish[v];});  // 完成时刻倒序即拓扑序
        for(int u:order) {Time tail=0;for(int e=g.firstEdge(u);e!=-1;e=g.nextEdge(e)) tail=std::max(tail,rank[g.edgeTo(e)]);rank[u]=g.task(u).duration+tail;}
    }
    auto key=[&](int u)->Time {
        switch(a.policy) {
            case Policy::FIFO:return release[u];
            case Policy::Shortest:return g.task(u).duration;  // 短任务优先
            case Policy::Critical:return -rank[u];  // 尾长越大越优先
            default:return g.task(u).priority;
        }
    };
    // Releases come from the submitted finish times, already checked against every edge.
    // Sorting once avoids the old O(n) scan at each dispatch/completion event.
    std::vector<int> releaseOrder(n);std::iota(releaseOrder.begin(),releaseOrder.end(),0);  // 按就绪时刻排一遍
    std::sort(releaseOrder.begin(),releaseOrder.end(),[&](int u,int v){return release[u]<release[v]||(release[u]==release[v]&&u<v);});
    std::set<std::pair<Time,int>> pending;
    Time end[8]={},now=0,wait=0;int row=0,peak=0,nextRelease=0;  // 各 CPU 忙完时刻
    while(row<n) {
        while(nextRelease<n&&release[releaseOrder[nextRelease]]<=now) {
            int u=releaseOrder[nextRelease++];pending.emplace(key(u),u);  // 进入就绪集合
        }
        peak=std::max(peak,static_cast<int>(pending.size()));  // 记录就绪峰值
        for(int k=0;k<m&&!pending.empty();++k) if(end[k]<=now) {  // 按 CPU 号派发
            auto it=pending.begin();const int best=it->second;
            if(s.rows[row].vertex!=best||a.cpu[row]!=k||s.rows[row].start!=now) return fail("Dispatch policy/CPU order or unnecessary idle time");
            pending.erase(it);end[k]=s.rows[row].finish;wait+=s.rows[row].wait();++row;
            if(row==n) break;
        }
        if(row==n) break;
        Time next=work+1;for(int k=0;k<m;++k) if(end[k]>now) next=std::min(next,end[k]);  // 跳到最近完成事件
        if(next>work) return fail("Blocked replay");  // 推不动说明有阻塞
        now=next;
    }
    Time makespan=0;for(int k=0;k<m;++k) makespan=std::max(makespan,end[k]);  // 由完成时刻重算工期
    if(s.makespan!=makespan||s.totalWait!=wait||s.peak!=peak) return fail("Incorrect statistics");  // 三项统计都要对上
    return true;
}
}
