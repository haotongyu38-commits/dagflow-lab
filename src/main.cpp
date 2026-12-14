#include "io/TaskLoader.h"
#include <fstream>
#include <iostream>
#include <string>
int main(int argc,char** argv) {
    if (argc==2 && std::string(argv[1])=="--version") { std::cout<<"DagFlow Lab 0.1.0\n"; return 0; }
    if (argc==3) {
        std::ifstream tasks(argv[1]), deps(argv[2]); dagflow::TaskGraph graph; std::string error;
        if (!tasks || !deps) { std::cerr<<"Unable to open input files\n"; return 1; }
        if (!dagflow::loadTasks(tasks,deps,graph,error)) { std::cerr<<error<<'\n'; return 1; }
        dagflow::printGraph(std::cout,graph); return 0;
    }
    std::cout<<"DagFlow Lab — P1\nUsage: dagflow tasks.csv deps.csv\n"; return argc==1?0:1;
}
