#include "io/TaskLoader.h"
#include "algorithms/TopologicalSort.h"
#include "algorithms/PriorityScheduler.h"
#include <charconv>
#include <fstream>
#include <iostream>
#include <string>
using namespace dagflow;
namespace {
bool load(const std::string& a,const std::string& b,TaskGraph& g) {
    std::ifstream tasks(a),deps(b); std::string error;
    if(!tasks||!deps) {std::cout<<"Unable to open input files\n"; return false;}
    if(!loadTasks(tasks,deps,g,error)) {std::cout<<error<<'\n'; return false;}
    std::cout<<"Loaded "<<g.vertexCount()<<" tasks, "<<g.edgeCount()<<" dependencies\n"; return true;
}
bool topology(const TaskGraph& g) {
    const auto r=topologicalSort(g);
    if(!r.acyclic) {std::cout<<"Cycle detected: scheduling rejected\n"; return false;}
    std::cout<<"Topological order:";
    for(int i=0;i<r.count;++i) std::cout<<' '<<g.task(r.order[i]).id;
    std::cout<<'\n'; return true;
}
bool prompt(const char* label,std::string& value) {std::cout<<label; return static_cast<bool>(std::getline(std::cin,value));}
bool number(const std::string& s,Time& n) {auto r=std::from_chars(s.data(),s.data()+s.size(),n);return r.ec==std::errc{}&&r.ptr==s.data()+s.size();}
int menu() {
    TaskGraph g; ScheduleResult s; std::string choice,a,b;
    while(true) {
        std::cout<<"\n=== DagFlow Lab ===\n1 Load CSV files\n2 Graph and indegrees\n3 Topological sort\n4 Priority schedule (ordered list)\n5 Timeline\n6 Statistics and wait ranking\n7 Task query\n8 Interval query\n9 Save schedule report\n0 Exit\n";
        if(!prompt("Choice: ",choice)||choice=="0") return 0;
        if(choice=="1") {
            if(!prompt("Tasks CSV: ",a)||!prompt("Dependencies CSV: ",b)) return 0;
            if(load(a,b,g)) s={}; // Invalidate only after successful graph replacement.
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
                if(std::ifstream(a).good()) {std::cout<<"File exists; choose a new path\n";continue;}
                std::ofstream out(a); bool ok=out&&saveSchedule(out,g,s); out.close();
                std::cout<<(ok&&out?"Saved report\n":"Unable to save report\n");
            }
        } else std::cout<<"Invalid menu choice\n";
    }
}
}
int main(int argc,char** argv) {
    if(argc==2&&std::string(argv[1])=="--version") {std::cout<<"DagFlow Lab 0.1.0\n";return 0;}
    if(argc==1) return menu();
    if(argc==3) {
        TaskGraph g; if(!load(argv[1],argv[2],g))return 1;
        printGraph(std::cout,g); if(!topology(g))return 2;
        auto s=prioritySchedule(g);if(!s.valid)return 2;printSchedule(std::cout,g,s);return 0;
    }
    std::cerr<<"Usage: dagflow [tasks.csv deps.csv]\n";return 1;
}
