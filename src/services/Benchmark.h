#pragma once
#include "algorithms/AdvancedScheduler.h"
#include <algorithm>
#include <random>
#include <vector>
namespace dagflow {
enum class Shape { Chain, Wide, Layered };
inline const char* shapeName(Shape s) {
    return s==Shape::Chain?"chain":s==Shape::Wide?"wide":"layered";  // 形状名
}
// Layered DAG: each vertex depends on up to three distinct vertices in the preceding layer.
inline TaskGraph generateDag(int n,Shape shape,std::uint32_t seed) {
    if(n<1||n>100000) throw std::invalid_argument("task count must be 1-100000");  // 规模上限
    TaskGraph g(n,shape==Shape::Chain?n-1:shape==Shape::Wide?0:3*n);  // 边数按最大预留
    std::mt19937 rng(seed);  // 固定种子可复现
    for(int i=0;i<n;++i) if(!g.addTask({"J"+std::to_string(i),"Synthetic task",1+int(rng()%20),1+int(rng()%10)})) throw std::logic_error("generator task");
    auto edge=[&](int u,int v){if(!g.addDependency(u,v)) throw std::logic_error("generator edge");};
    if(shape==Shape::Chain) for(int i=1;i<n;++i) edge(i-1,i);  // 链：前一个指向后一个
    if(shape==Shape::Layered) {
        constexpr int width=32;  // 每层固定宽度
        for(int v=width;v<n;++v) {
            int base=(v/width-1)*width,offset=int(rng()%width);  // 随机起点
            for(int j=0;j<3;++j) edge(base+(offset+j)%width,v);  // 每点最多三个前驱
        }
    }
    return g;
}
inline bool equalSchedules(const AdvancedResult& a,const AdvancedResult& b) {
    const auto& x=a.schedule;const auto& y=b.schedule;
    if(!x.valid||!y.valid||x.count!=y.count||x.makespan!=y.makespan||x.totalWait!=y.totalWait||x.peak!=y.peak) return false;
    for(int i=0;i<x.count;++i) {
        const auto& r=x.rows[i];const auto& s=y.rows[i];
        if(r.vertex!=s.vertex||r.ready!=s.ready||r.start!=s.start||r.finish!=s.finish||a.cpu[i]!=b.cpu[i]) return false;
    }
    return true;
}
struct Samples { double median=0,p95=0; };  // 中位数与 p95
inline Samples summarize(std::vector<double> v) {
    if(v.empty()) throw std::invalid_argument("empty samples");
    std::sort(v.begin(),v.end());const auto n=v.size();  // 排序后取分位
    return {(v[(n-1)/2]+v[n/2])/2,v[n-1-(n/20)]};  // 偶数取均值，p95 取高位
}
struct BenchmarkResult {int tasks=0,edges=0,peak=0;Time makespan=0;Samples build,list,heap,listPop,heapPop;};
inline BenchmarkResult benchmark(int n,Shape shape,std::uint32_t seed,int repeats=11) {
    if(repeats<3||repeats>101) throw std::invalid_argument("repeats must be 3-101");  // 重复次数范围
    using Clock=std::chrono::steady_clock;
    auto ms=[](Clock::time_point start){return std::chrono::duration<double,std::milli>(Clock::now()-start).count();};  // 换算成毫秒
    std::vector<double> builds,lists,heaps,listPops,heapPops;
    auto warm=generateDag(n,shape,seed);
    if(!equalSchedules(advancedSchedule(warm,1,false),advancedSchedule(warm,1,true))) throw std::logic_error("warmup mismatch");  // 预热并核对一致性
    BenchmarkResult result;result.tasks=n;result.edges=warm.edgeCount();
    for(int i=0;i<repeats;++i) {
        auto start=Clock::now();auto g=generateDag(n,shape,seed);builds.push_back(ms(start));  // 只计建图耗时
        AdvancedResult a,b;
        auto run=[&](bool heap){auto t=Clock::now();auto r=advancedSchedule(g,1,heap);(heap?heaps:lists).push_back(ms(t));return r;};
        if(i%2==0){a=run(false);b=run(true);}else{b=run(true);a=run(false);}  // 交替顺序抵消偏差
        if(!equalSchedules(a,b)) throw std::logic_error("benchmark mismatch");  // 两种容器结果必须相同
        result.peak=a.schedule.peak;result.makespan=a.schedule.makespan;
        // Separate instrumented runs: pop timing never contaminates full-schedule timing.
        auto l=advancedSchedule(g,1,false,true),h=advancedSchedule(g,1,true,true);  // 单独跑带计时的版本
        if(!equalSchedules(a,l)||!equalSchedules(b,h)) throw std::logic_error("instrumentation mismatch");
        listPops.push_back(double(l.popNs)/n);heapPops.push_back(double(h.popNs)/n);  // 出堆耗时摊到每任务
    }
    result.build=summarize(builds);result.list=summarize(lists);result.heap=summarize(heaps);
    result.listPop=summarize(listPops);result.heapPop=summarize(heapPops);return result;
}
}
