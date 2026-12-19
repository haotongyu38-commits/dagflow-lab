#include "services/Benchmark.h"
#include <charconv>
#include <iomanip>
#include <iostream>
#include <string>
using namespace dagflow;
int main(int argc,char** argv) {
    int n=10000,repeats=11;  // 默认一万任务、重复 11 次
    auto parse=[](const char* s,int& v){std::string x(s);auto r=std::from_chars(x.data(),x.data()+x.size(),v);return r.ec==std::errc{}&&r.ptr==x.data()+x.size();};
    if(argc>3||(argc>=2&&!parse(argv[1],n))||(argc==3&&!parse(argv[2],repeats))||n<1||n>100000||repeats<3||repeats>101){std::cerr<<"Usage: dagflow_benchmark [tasks 1-100000] [repeats 3-101]\n";return 1;}
    try {  // 基准内部失败会抛异常
        std::cout<<"shape,tasks,edges,peak,makespan,seed,repeats,build_p50_ms,build_p95_ms,list_p50_ms,list_p95_ms,heap_p50_ms,heap_p95_ms,list_pop_p50_ns_per_task,heap_pop_p50_ns_per_task\n"<<std::fixed<<std::setprecision(6);
        for(auto shape:{Shape::Chain,Shape::Wide,Shape::Layered}) {  // 三种形状各测一遍
            const auto r=benchmark(n,shape,20261214,repeats);  // 固定种子便于复现
            std::cout<<shapeName(shape)<<','<<r.tasks<<','<<r.edges<<','<<r.peak<<','<<r.makespan<<",20261214,"<<repeats<<','<<r.build.median<<','<<r.build.p95<<','<<r.list.median<<','<<r.list.p95<<','<<r.heap.median<<','<<r.heap.p95<<','<<r.listPop.median<<','<<r.heapPop.median<<'\n';
        }
    } catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 2;}  // 返回 2 以区别用法错误
}
