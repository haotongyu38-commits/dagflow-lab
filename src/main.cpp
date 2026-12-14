#include "io/TaskLoader.h"
#include "algorithms/TopologicalSort.h"
#include <fstream>
#include <iostream>
#include <string>
int main(int argc,char** argv) {
    if (argc==2 && std::string(argv[1])=="--version") { std::cout<<"DagFlow Lab 0.1.0\n"; return 0; }
    if (argc==3) {
        std::ifstream tasks(argv[1]), deps(argv[2]); dagflow::TaskGraph graph; std::string error;
        if (!tasks || !deps) { std::cerr<<"Unable to open input files\n"; return 1; }
        if (!dagflow::loadTasks(tasks,deps,graph,error)) { std::cerr<<error<<'\n'; return 1; }
        dagflow::printGraph(std::cout,graph);
        const auto result=dagflow::topologicalSort(graph);
        if(!result.acyclic) { std::cerr<<"Cycle detected: scheduling rejected\n"; return 2; }
        std::cout<<"Topological order:";
        for(int i=0;i<result.count;++i) std::cout<<' '<<graph.task(result.order[i]).id;
        std::cout<<'\n'; return 0;
    }
    std::cout<<"DagFlow Lab — P2\nUsage: dagflow tasks.csv deps.csv\n"; return argc==1?0:1;
}
