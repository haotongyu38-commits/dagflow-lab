#include "io/TaskLoader.h"
#include "algorithms/TopologicalSort.h"
#include "algorithms/PriorityScheduler.h"
#include "algorithms/AdvancedScheduler.h"
#include "structures/GraphEditor.h"
#include "services/ResultValidator.h"
#include "algorithms/CyclePath.h"
#include "io/ExportBundle.h"
#include <filesystem>
#include <charconv>
#include <fstream>
#include <iostream>
#include <string>
using namespace dagflow;
namespace {
bool load(const std::string& a,const std::string& b,TaskGraph& g) {
    std::ifstream tasks(a),deps(b); std::string error;
    if(!tasks||!deps) {std::cout<<"Unable to open input files\n"; return false;}  // 文件打不开就放弃
    if(!loadTasks(tasks,deps,g,error)) {std::cout<<error<<'\n'; return false;}  // 失败时保留旧图
    std::cout<<"Loaded "<<g.vertexCount()<<" tasks, "<<g.edgeCount()<<" dependencies\n"; return true;
}
bool topology(const TaskGraph& g) {
    const auto r=topologicalSort(g);
    if(!r.acyclic) {  // 有环则禁止调度
        std::cout<<"Cycle detected: scheduling rejected\nCycle path:";
        for(int u:cyclePath(g)) std::cout<<' '<<g.task(u).id;
        std::cout<<'\n';return false;
    }
    std::cout<<"Topological order:";
    for(int i=0;i<r.count;++i) std::cout<<' '<<g.task(r.order[i]).id;
    std::cout<<'\n'; return true;
}
bool prompt(const char* label,std::string& value) {std::cout<<label; return static_cast<bool>(std::getline(std::cin,value));}  // 读到流结束返回假
bool number(const std::string& s,Time& n) {auto r=std::from_chars(s.data(),s.data()+s.size(),n);return r.ec==std::errc{}&&r.ptr==s.data()+s.size();}
int menu() {
    TaskGraph g; ScheduleResult s; std::string choice,a,b;
    while(true) {
        std::cout<<"\n=== DagFlow Lab / 任务调度工作台 ===\n1 读入 CSV / Load CSV files\n2 图信息与入度 / Graph and indegrees\n3 拓扑排序与判环 / Topological sort\n4 有序表优先级调度 / Priority schedule\n5 时间轴 / Timeline\n6 统计与等待排名 / Statistics\n7 任务查询 / Task query\n8 区间查询 / Interval query\n9 保存串行报告 / Save schedule report\n10 堆与线性表比较 / Heap comparison\n11 AOE 关键路径 / Critical path\n12 并行调度 (1-8) / Parallel schedule\n13 编辑任务和依赖 / Edit graph\n14 策略比较与推荐 / Compare policies\n15 保存任务图 CSV / Save graph\n16 导出可视化数据 / Export bundle\n17 保存并退出 / Save and exit\n0 直接退出 / Exit\n";
        if(!prompt("Choice: ",choice)||choice=="0") return 0;
        if(choice=="1") {
            if(!prompt("Tasks CSV: ",a)||!prompt("Dependencies CSV: ",b)) return 0;
            if(load(a,b,g)) s={}; // Invalidate only after successful graph replacement.
        } else if(choice=="14") {
            if(!g.vertexCount()) {std::cout<<"Load a graph first\n";continue;}
            Time m;if(!prompt("Processors (1-8): ",a))return 0;
            if(!number(a,m)||m<1||m>8) {std::cout<<"Invalid processor count\n";continue;}  // 台数非法回到菜单
            std::string error;auto review=reviewPolicies(g,static_cast<int>(m),error);
            if(!review.valid) std::cout<<error<<'\n';else printReview(std::cout,review);  // 无效只打印原因
        } else if(choice=="17") {
            if(!g.vertexCount()) {std::cout<<"Load a graph first\n";continue;}
            std::string error;
            if(!prompt("New export directory: ",a))return 0;
            if(exportBundle(a,g,s.valid?1:0,Policy::Priority,error)) {std::cout<<"Export saved\n";return 0;}  // 没调度过就传 0 台
            std::cout<<error<<'\n';
        } else if(choice=="15"||choice=="16") {
            if(!g.vertexCount()) {std::cout<<"Load a graph first\n";continue;}
            Time m=0;Policy policy=Policy::Priority;std::string error;
            if(choice=="16") {
                if(!prompt("Processors (1-8): ",a))return 0;
                if(!number(a,m)||m<1||m>8){std::cout<<"Invalid processor count\n";continue;}
                Time p;if(!prompt("Policy: 1 Priority, 2 FIFO, 3 Shortest, 4 Critical: ",a))return 0;
                if(!number(a,p)||p<1||p>4){std::cout<<"Invalid policy\n";continue;}
                policy=static_cast<Policy>(p-1);  // 菜单编号比枚举大 1
            }
            if(!prompt("New export directory: ",a))return 0;
            if(exportBundle(a,g,static_cast<int>(m),policy,error))std::cout<<"Export saved\n";else std::cout<<error<<'\n';
        } else if(choice=="13") {
            if(!g.vertexCount()) {std::cout<<"Load a graph first\n";continue;}
            std::string op,id,name,from,to,newFrom,newTo,error;bool ok=false;
            if(!prompt("Edit: 1 add task, 2 delete task, 3 replace task, 4 add dependency, 5 delete dependency, 6 replace dependency: ",op)) return 0;
            if(op=="1"||op=="2"||op=="3") {
                Task value;Time duration,priority;
                if(op!="1"&&!prompt("Existing task ID: ",id)) return 0;
                if(op!="2") {
                    if(!prompt("New ID: ",value.id)||!prompt("Name: ",value.name)||!prompt("Duration: ",a)||!prompt("Priority: ",b)) return 0;
                    if(!number(a,duration)||!number(b,priority)||duration<1||duration>20||priority<1||priority>10) {std::cout<<"Invalid task values\n";continue;}
                    value.duration=static_cast<int>(duration);value.priority=static_cast<int>(priority);
                }
                ok=editTask(g,op=="1"?EditKind::Add:op=="2"?EditKind::Remove:EditKind::Replace,id,value,error);  // 把操作编号翻成枚举
            } else if(op=="4"||op=="5"||op=="6") {
                if(op!="4"&&(!prompt("Existing from: ",from)||!prompt("Existing to: ",to))) return 0;
                if(op!="5"&&(!prompt("New from: ",newFrom)||!prompt("New to: ",newTo))) return 0;
                ok=editDependency(g,op=="4"?EditKind::Add:op=="5"?EditKind::Remove:EditKind::Replace,from,to,newFrom,newTo,error);
            } else {std::cout<<"Invalid edit choice\n";continue;}
            if(ok) {s={};std::cout<<"Graph updated; run scheduling again\n";}else std::cout<<error<<'\n';  // 图变了要清掉旧结果
        } else if(choice=="10"||choice=="11"||choice=="12") {
            if(!g.vertexCount()) {std::cout<<"Load a graph first\n";continue;}
            if(choice=="10") {
                auto h=advancedSchedule(g,1,true,true),l=advancedSchedule(g,1,false,true);
                if(!h.schedule.valid||!l.schedule.valid) {std::cout<<"Cycle detected: scheduling rejected\n";continue;}  // 有环就拒绝调度
                printAdvanced(std::cout,g,h);
                std::cout<<"Heap pop total (ns): "<<h.popNs<<"\nList pop total (ns): "<<l.popNs<<"\nSingle instrumented run; timer overhead included\n";
            } else if(choice=="11") {auto c=criticalPath(g);printCritical(std::cout,g,c);if(c.valid) std::cout<<"Serial makespan: "<<prioritySchedule(g).makespan<<'\n';}
            else {Time m;if(!prompt("Processors (1-8): ",a))return 0;if(!number(a,m)||m<1||m>8) {std::cout<<"Invalid processor count\n";continue;}
                auto r=advancedSchedule(g,static_cast<int>(m));printAdvanced(std::cout,g,r);auto c=criticalPath(g);if(r.schedule.valid&&c.valid)std::cout<<"AOE theoretical makespan: "<<c.duration<<'\n';}
        } else if(choice=="2"||choice=="3"||choice=="4"||choice=="5"||choice=="6"||choice=="7"||choice=="8"||choice=="9") {
            if(!g.vertexCount()) {std::cout<<"Load a graph first\n";continue;}
            if(choice=="2") printGraph(std::cout,g);
            else if(choice=="3") topology(g);
            else if(choice=="4") {s=prioritySchedule(g);if(!s.valid) std::cout<<"Cycle detected: scheduling rejected\n";else printSchedule(std::cout,g,s);}
            else if(choice=="5") printSchedule(std::cout,g,s);
            else if(choice=="6") printStatistics(std::cout,g,s);
            else if(choice=="7") {if(!prompt("Task ID: ",a))return 0; printTaskQuery(std::cout,g,s,a);}
            else if(choice=="8") {Time begin,end;if(!prompt("Begin: ",a)||!prompt("End (exclusive): ",b))return 0;if(!number(a,begin)||!number(b,end))std::cout<<"Invalid interval\n";else printInterval(std::cout,g,s,begin,end);}
            else {
                if(!s.valid) {std::cout<<"No valid schedule\n";continue;}
                if(!prompt("Output report path (.txt): ",a))return 0;
                std::error_code ec;const auto status=std::filesystem::symlink_status(a,ec);
                if((ec&&ec!=std::errc::no_such_file_or_directory)||status.type()!=std::filesystem::file_type::not_found) {std::cout<<"File exists or path is inaccessible; choose a new path\n";continue;}
                std::ofstream out(a); bool ok=out&&saveSchedule(out,g,s); out.close();
                std::cout<<(ok&&out?"Saved report\n":"Unable to save report\n");
            }
        } else std::cout<<"Invalid menu choice\n";
    }
}
}
int main(int argc,char** argv) {
    if(argc==2&&std::string(argv[1])=="--version") {std::cout<<"DagFlow Lab 0.1.0\n";return 0;}  // 只打版本号就退出
    if(argc==1) return menu();
    // Non-interactive export for reproducible visualization and teaching demonstrations.
    if(argc==7&&std::string(argv[1])=="--export") {
        Time m;const std::string name=argv[5];Policy p=Policy::Priority;bool found=false;
        for(auto candidate:{Policy::Priority,Policy::FIFO,Policy::Shortest,Policy::Critical})
            if(name==policyName(candidate)){p=candidate;found=true;}  // 按名字认出策略
        if(!number(argv[4],m)||m<1||m>8||!found) {std::cerr<<"Invalid processor count or policy\n";return 1;}
        TaskGraph g;if(!load(argv[2],argv[3],g))return 1;  // 读入失败返回 1
        std::string error;if(!exportBundle(argv[6],g,static_cast<int>(m),p,error)){std::cerr<<error<<'\n';return 2;}  // 导出失败返回 2
        std::cout<<"Export saved\n";return 0;
    }
    if(argc==3) {
        TaskGraph g; if(!load(argv[1],argv[2],g))return 1;
        printGraph(std::cout,g); if(!topology(g))return 2;  // 有环返回 2
        auto s=prioritySchedule(g);if(!s.valid)return 2;printSchedule(std::cout,g,s);return 0;  // 调度无效同样返回 2
    }
    std::cerr<<"Usage: dagflow [tasks.csv deps.csv]\n       dagflow --export tasks.csv deps.csv processors Priority|FIFO|Shortest|Critical new_directory\n";return 1;
}
