#include "services/Benchmark.h"
#include "services/ResultValidator.h"
#include "structures/GraphEditor.h"
#include <iostream>
using namespace dagflow;
int main() {
    TaskGraph g(2049,0);  // 容量比任务数多一个
    for(int i=0;i<2048;++i) if(!g.addTask({"key"+std::to_string(i),"task",1,1})) return 1;  // 插入 2048 个最小合法任务
    for(int i=0;i<2048;++i) if(g.findTask("key"+std::to_string(i))!=i) return 2;  // 每个编号都要能查回
    if(g.findTask("missing")!=-1||g.addTask({"key0","task",1,1})) return 3;  // 查不到给 -1，重复 id 拒绝
    TaskGraph moved(std::move(g));if(g.findTask("key0")!=-1||moved.findTask("key2047")!=2047) return 4;  // 移动后源图变空
    TaskGraph small(2,0);small.addTask({"a","a",1,1});std::string error;
    if(!editTask(small,EditKind::Replace,"a",{"b","b",1,1},error)||small.findTask("a")!=-1||small.findTask("b")!=0) return 5;  // 改 id 后索引跟着走
    for(auto shape:{Shape::Chain,Shape::Wide,Shape::Layered}) {
        auto a=generateDag(100,shape,42),b=generateDag(100,shape,42);
        if(a.edgeCount()!=b.edgeCount()||a.edgeCount()!=(shape==Shape::Chain?99:shape==Shape::Wide?0:204)) return 6;  // 三种形状边数固定
        for(int i=0;i<100;++i) if(a.task(i).duration!=b.task(i).duration||a.task(i).priority!=b.task(i).priority) return 7;  // 时长与优先级也一样
        auto r=advancedSchedule(a,2);if(!validateResult(a,r,error)) return 8;  // 生成的图必须是合法 DAG
        auto report=benchmark(100,shape,42,3);
        if(report.tasks!=100||report.makespan<=0||report.peak<1||report.peak>100||(shape==Shape::Chain&&report.peak!=1)||(shape==Shape::Wide&&report.peak!=100)||report.heap.p95<report.heap.median) return 9;
    }
    auto stats=summarize({1,2,3,4});if(stats.median!=2.5||stats.p95!=4) return 10;  // 中位数 2.5、p95 为 4
    std::cout<<"ID index, generator and benchmark checks passed\n";
}
