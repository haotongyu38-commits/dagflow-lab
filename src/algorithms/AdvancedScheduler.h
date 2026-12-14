#pragma once
#include "PriorityScheduler.h"
#include "TopologicalSort.h"
#include "structures/MinHeap.h"
#include "structures/OrderedList.h"
#include <chrono>
#include <limits>
#include <ostream>
namespace dagflow {
struct AdvancedResult {
    ScheduleResult schedule;
    std::unique_ptr<int[]> cpu; // indexed by schedule row, zero-based
    int processors=0;
    Policy policy=Policy::Priority;
    std::int64_t popNs=0;
};
inline std::unique_ptr<Time[]> bottomRanks(const TaskGraph& g) {
    const auto t=topologicalSort(g); if(!t.acyclic) return {};
    auto rank=std::make_unique<Time[]>(g.vertexCount());
    for(int i=t.count-1;i>=0;--i) {
        int u=t.order[i]; Time tail=0;
        for(int e=g.firstEdge(u);e!=-1;e=g.nextEdge(e)) if(rank[g.edgeTo(e)]>tail) tail=rank[g.edgeTo(e)];
        rank[u]=g.task(u).duration+tail;
    }
    return rank;
}
namespace detail {
template<class Queue>
AdvancedResult simulate(const TaskGraph& g,int m,bool measure,Policy policy) {
    const int n=g.vertexCount();
    if(n==0 || m<1 || m>8) return {};
    AdvancedResult a; a.processors=m; a.policy=policy; auto& s=a.schedule;
    s.rows=std::make_unique<ScheduledTask[]>(n); a.cpu=std::make_unique<int[]>(n);
    auto degree=std::make_unique<int[]>(n); auto ready=std::make_unique<Time[]>(n);
    auto rank=policy==Policy::Critical?bottomRanks(g):nullptr;
    if(policy==Policy::Critical && !rank) return {};
    Queue q(g,ReadyOrder{policy,ready.get(),rank.get()}); int running[8]; Time end[8]={};
    for(int k=0;k<m;++k) running[k]=-1;
    for(int i=0;i<n;++i) {degree[i]=g.inDegree(i);if(!degree[i]) q.push(i);}
    Time now=0; int completed=0;
    while(completed<n) {
        if(q.size()>s.peak) s.peak=q.size();
        for(int k=0;k<m && q.size();++k) if(running[k]<0) {
            int u;
            if(measure) {
                auto t=std::chrono::steady_clock::now();u=q.pop();
                a.popNs+=std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-t).count();
            } else u=q.pop();
            running[k]=u;end[k]=now+g.task(u).duration;
            a.cpu[s.count]=k;s.rows[s.count++]={u,ready[u],now,end[k]};s.totalWait+=now-ready[u];
        }
        Time next=std::numeric_limits<Time>::max();
        for(int k=0;k<m;++k) if(running[k]>=0 && end[k]<next) next=end[k];
        if(next==std::numeric_limits<Time>::max()) return {}; // cycle or blocked graph
        now=next;
        // Batch all simultaneous completions before any new dispatch.
        for(int k=0;k<m;++k) if(running[k]>=0 && end[k]==now) {
            int u=running[k];running[k]=-1;++completed;
            for(int e=g.firstEdge(u);e!=-1;e=g.nextEdge(e)) {
                int v=g.edgeTo(e);if(--degree[v]==0) {ready[v]=now;q.push(v);}
            }
        }
    }
    s.makespan=now;s.valid=true;return a;
}
}
inline AdvancedResult advancedSchedule(const TaskGraph& g,int processors,bool heap=true,bool measure=false,Policy policy=Policy::Priority) {
    return heap?detail::simulate<MinHeap>(g,processors,measure,policy):detail::simulate<OrderedList>(g,processors,measure,policy);
}
struct CriticalResult {
    bool valid=false; Time duration=0;
    std::unique_ptr<Time[]> earliest,latest; // start times by vertex
    std::unique_ptr<int[]> path; int pathCount=0,criticalCount=0;
};
inline CriticalResult criticalPath(const TaskGraph& g) {
    const int n=g.vertexCount();const auto topo=topologicalSort(g);
    if(!n || !topo.acyclic || n>(std::numeric_limits<int>::max()-2)/3 || g.edgeCount()>std::numeric_limits<int>::max()-3*n) return {};
    // Explicit AOE graph: source=2*n, sink=2*n+1; task i is edge 2*i -> 2*i+1.
    const int source=2*n,sink=source+1,N=sink+1;
    struct Arc {int to,next,weight,task;};
    auto head=std::make_unique<int[]>(N);auto edges=std::make_unique<Arc[]>(3*n+g.edgeCount());int count=0;
    for(int i=0;i<N;++i) head[i]=-1;
    auto add=[&](int u,int v,int w,int task){edges[count]={v,head[u],w,task};head[u]=count++;};
    for(int i=0;i<n;++i) {
        add(2*i,2*i+1,g.task(i).duration,i);
        if(!g.inDegree(i)) add(source,2*i,0,-1);
        if(g.firstEdge(i)==-1) add(2*i+1,sink,0,-1);
        for(int e=g.firstEdge(i);e!=-1;e=g.nextEdge(e)) add(2*i+1,2*g.edgeTo(e),0,-1);
    }
    auto order=std::make_unique<int[]>(N);order[0]=source;order[N-1]=sink;
    for(int i=0;i<n;++i) {order[2*i+1]=2*topo.order[i];order[2*i+2]=2*topo.order[i]+1;}
    auto ve=std::make_unique<Time[]>(N),vl=std::make_unique<Time[]>(N);
    for(int i=0;i<N;++i) {int u=order[i];for(int e=head[u];e!=-1;e=edges[e].next) {const auto& a=edges[e];if(ve[u]+a.weight>ve[a.to]) ve[a.to]=ve[u]+a.weight;}}
    for(int i=0;i<N;++i) vl[i]=ve[sink];
    for(int i=N-1;i>=0;--i) {int u=order[i];for(int e=head[u];e!=-1;e=edges[e].next) {const auto& a=edges[e];if(vl[a.to]-a.weight<vl[u]) vl[u]=vl[a.to]-a.weight;}}
    CriticalResult r;r.duration=ve[sink];r.earliest=std::make_unique<Time[]>(n);r.latest=std::make_unique<Time[]>(n);r.path=std::make_unique<int[]>(n);
    for(int i=0;i<n;++i) {r.earliest[i]=ve[2*i];r.latest[i]=vl[2*i+1]-g.task(i).duration;if(r.earliest[i]==r.latest[i]) ++r.criticalCount;}
    for(int u=source;u!=sink;) {
        int e=head[u];while(e!=-1 && ve[u]+edges[e].weight!=vl[edges[e].to]) e=edges[e].next;
        if(e==-1) return {}; // internal invariant
        if(edges[e].task>=0) r.path[r.pathCount++]=edges[e].task;
        u=edges[e].to;
    }
    r.valid=true;return r;
}
inline void printAdvanced(std::ostream& out,const TaskGraph& g,const AdvancedResult& a) {
    const auto& s=a.schedule;if(!s.valid) {out<<"No valid schedule\n";return;}
    Time work=0;
    for(int i=0;i<s.count;++i) {const auto& r=s.rows[i];work+=r.finish-r.start;out<<g.task(r.vertex).id<<" CPU="<<a.cpu[i]+1<<" ready="<<r.ready<<" start="<<r.start<<" finish="<<r.finish<<" wait="<<r.wait()<<'\n';}
    out<<"Parallel makespan: "<<s.makespan<<"\nTotal wait: "<<s.totalWait<<"\nAverage wait: "<<s.averageWait()<<"\nPeak ready: "<<s.peak<<"\nUtilization (%): "<<100.0*work/(a.processors*static_cast<double>(s.makespan))<<'\n';
}
inline void printCritical(std::ostream& out,const TaskGraph& g,const CriticalResult& r) {
    if(!r.valid) {out<<"No valid critical path\n";return;}
    out<<"AOE theoretical makespan: "<<r.duration<<"\nCritical activities: "<<r.criticalCount<<"\nCritical path:";
    for(int i=0;i<r.pathCount;++i) out<<' '<<g.task(r.path[i]).id;
    out<<'\n';for(int i=0;i<g.vertexCount();++i) out<<g.task(i).id<<" ES="<<r.earliest[i]<<" LS="<<r.latest[i]<<" slack="<<r.latest[i]-r.earliest[i]<<'\n';
}
}
