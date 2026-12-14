#include "services/Benchmark.h"
#include "services/ResultValidator.h"
#include "structures/GraphEditor.h"
#include <iostream>
using namespace dagflow;
int main() {
    TaskGraph g(2049,0);
    for(int i=0;i<2048;++i) if(!g.addTask({"key"+std::to_string(i),"task",1,1})) return 1;
    for(int i=0;i<2048;++i) if(g.findTask("key"+std::to_string(i))!=i) return 2;
    if(g.findTask("missing")!=-1||g.addTask({"key0","task",1,1})) return 3;
    TaskGraph moved(std::move(g));if(g.findTask("key0")!=-1||moved.findTask("key2047")!=2047) return 4;
    TaskGraph small(2,0);small.addTask({"a","a",1,1});std::string error;
    if(!editTask(small,EditKind::Replace,"a",{"b","b",1,1},error)||small.findTask("a")!=-1||small.findTask("b")!=0) return 5;
    for(auto shape:{Shape::Chain,Shape::Wide,Shape::Layered}) {
        auto a=generateDag(100,shape,42),b=generateDag(100,shape,42);
        if(a.edgeCount()!=b.edgeCount()||a.edgeCount()!=(shape==Shape::Chain?99:shape==Shape::Wide?0:204)) return 6;
        for(int i=0;i<100;++i) if(a.task(i).duration!=b.task(i).duration||a.task(i).priority!=b.task(i).priority) return 7;
        auto r=advancedSchedule(a,2);if(!validateResult(a,r,error)) return 8;
        auto report=benchmark(100,shape,42,3);
        if(report.tasks!=100||report.makespan<=0||report.peak<1||report.peak>100||(shape==Shape::Chain&&report.peak!=1)||(shape==Shape::Wide&&report.peak!=100)||report.heap.p95<report.heap.median) return 9;
    }
    auto stats=summarize({1,2,3,4});if(stats.median!=2.5||stats.p95!=4) return 10;
    std::cout<<"ID index, generator and benchmark checks passed\n";
}
