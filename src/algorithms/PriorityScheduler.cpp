#include "PriorityScheduler.h"
#include "structures/OrderedList.h"
#include <ostream>
namespace dagflow {
ScheduleResult prioritySchedule(const TaskGraph& g) {
    ScheduleResult s; int n=g.vertexCount();
    s.rows=std::make_unique<ScheduledTask[]>(n);  // 每个任务预留一行
    auto degree=std::make_unique<int[]>(n);  // 入度副本，不改原图
    auto ready=std::make_unique<Time[]>(n);  // 最早可开始时刻
    OrderedList q(g);  // 有序线性表作就绪集合
    for(int i=0;i<n;++i) { degree[i]=g.inDegree(i); if(!degree[i]) q.push(i); }  // 入度为零就先入就绪集合
    s.peak=q.size();  // 初始就绪数计入峰值
    while(q.size()) {  // 就绪集合空即结束
        int u=q.pop(); Time start=s.makespan, finish=start+g.task(u).duration;  // 取优先级最高者，机器不空闲
        s.rows[s.count++]={u,ready[u],start,finish};  // 记录一行调度时序
        s.totalWait+=start-ready[u]; s.makespan=finish;  // 等待=开始-就绪；推进总工期
        for(int e=g.firstEdge(u);e!=-1;e=g.nextEdge(e)) {
            int v=g.edgeTo(e); if(--degree[v]==0) { ready[v]=finish; q.push(v); }  // 入度降到零才就绪
        }
        if(q.size()>s.peak) s.peak=q.size();  // 更新就绪集合峰值
    }
    if(s.count!=n || n==0) return {}; // Never expose a partial cyclic schedule.
    s.valid=true; return s;
}
namespace {
void mergeSort(int* a,int* tmp,int l,int r,const ScheduleResult& s) {
    if(r-l<2) return;  // 只剩一个元素天然有序
    int m=l+(r-l)/2; mergeSort(a,tmp,l,m,s); mergeSort(a,tmp,m,r,s);  // 切成两半各自递归排好
    auto before=[&](int x,int y){const auto& p=s.rows[x];const auto& q=s.rows[y];return p.wait()>q.wait() || (p.wait()==q.wait() && p.vertex<q.vertex);};
    int i=l,j=m,k=l;
    while(i<m && j<r) tmp[k++]=before(a[j],a[i])?a[j++]:a[i++];  // 相等时取左边，保持稳定
    while(i<m) tmp[k++]=a[i++];
    while(j<r) tmp[k++]=a[j++];
    for(i=l;i<r;++i) a[i]=tmp[i];
}
void printRow(std::ostream& out,const TaskGraph& g,const ScheduledTask& r) {
    out<<g.task(r.vertex).id<<" ready="<<r.ready<<" start="<<r.start<<" finish="<<r.finish<<" wait="<<r.wait()<<'\n';
}
void summary(std::ostream& out,const ScheduleResult& s) {
    out<<"Makespan: "<<s.makespan<<"\nTotal wait: "<<s.totalWait<<"\nAverage wait: "<<s.averageWait()<<"\nPeak ready: "<<s.peak<<'\n';
}
void csvField(std::ostream& out,const std::string& value) {
    out<<'"'; for(char c:value) {if(c=='"') out<<'"'; out<<c;} out<<'"';  // CSV 引号加倍转义
}
}
std::unique_ptr<int[]> sortByWait(const ScheduleResult& s) {
    auto a=std::make_unique<int[]>(s.count),tmp=std::make_unique<int[]>(s.count);
    for(int i=0;i<s.count;++i) a[i]=i;
    mergeSort(a.get(),tmp.get(),0,s.count,s); return a;
}
void printSchedule(std::ostream& out,const TaskGraph& g,const ScheduleResult& s) {
    if(!s.valid) {out<<"No valid schedule\n"; return;}
    out<<"Timeline [start, finish):\n";
    for(int i=0;i<s.count;++i) printRow(out,g,s.rows[i]);
    summary(out,s);
}
void printStatistics(std::ostream& out,const TaskGraph& g,const ScheduleResult& s) {
    if(!s.valid) {out<<"No valid schedule\n"; return;}
    summary(out,s); auto order=sortByWait(s); out<<"Wait ranking (descending):\n";  // 先按等待降序排行再打印
    for(int i=0;i<s.count;++i) printRow(out,g,s.rows[order[i]]);
}
void printTaskQuery(std::ostream& out,const TaskGraph& g,const ScheduleResult& s,const std::string& id) {
    int v=g.findTask(id); if(v<0) {out<<"Unknown task: "<<id<<'\n'; return;}
    out<<id<<' '<<g.task(v).name<<" duration="<<g.task(v).duration<<" priority="<<g.task(v).priority<<"\nPredecessors:";
    for(int u=0;u<g.vertexCount();++u) for(int e=g.firstEdge(u);e!=-1;e=g.nextEdge(e)) if(g.edgeTo(e)==v) out<<' '<<g.task(u).id;
    out<<"\nSuccessors:"; for(int e=g.firstEdge(v);e!=-1;e=g.nextEdge(e)) out<<' '<<g.task(g.edgeTo(e)).id;
    out<<'\n'; if(s.valid) for(int i=0;i<s.count;++i) if(s.rows[i].vertex==v) printRow(out,g,s.rows[i]);  // 命中则补打印该任务行
}
void printInterval(std::ostream& out,const TaskGraph& g,const ScheduleResult& s,Time begin,Time end) {
    if(!s.valid) {out<<"No valid schedule\n"; return;}
    if(begin<0 || end<=begin) {out<<"Invalid interval\n"; return;}
    bool found=false;
    for(int i=0;i<s.count;++i) if(s.rows[i].start<end && s.rows[i].finish>begin) {printRow(out,g,s.rows[i]); found=true;}
    if(!found) out<<"No overlapping tasks\n";
}
bool saveSchedule(std::ostream& out,const TaskGraph& g,const ScheduleResult& s) {
    if(!s.valid) return false;
    out<<"id,ready,start,finish,wait\n";
    for(int i=0;i<s.count;++i) {const auto& r=s.rows[i]; csvField(out,g.task(r.vertex).id); out<<','<<r.ready<<','<<r.start<<','<<r.finish<<','<<r.wait()<<'\n';}
    out<<"\nmetric,value\nmakespan,"<<s.makespan<<"\ntotal_wait,"<<s.totalWait<<"\naverage_wait,"<<s.averageWait()<<"\npeak_ready,"<<s.peak<<'\n';
    out.flush(); return static_cast<bool>(out);  // 刷新并返回流状态
}
}
