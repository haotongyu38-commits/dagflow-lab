#include "io/TaskLoader.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace dagflow;
int main(int argc,char** argv) {
    if (argc!=2) return 1;  // 需要数据目录参数
    const std::string root=std::string(argv[1])+"/"; TaskGraph g; std::string error;
    auto load=[&](const std::string& t,const std::string& d) { std::ifstream a(root+t),b(root+d); return a&&b&&loadTasks(a,b,g,error); };
    if (!load("normal/tasks.csv","normal/deps.csv") || g.vertexCount()!=15 || g.edgeCount()!=23) return 2;  // 正常数据应为15任务23边
    const int expected[]={0,0,1,2,1,2,2,2,1,2,2,3,2,2,1};
    for(int i=0;i<15;++i) if(g.inDegree(i)!=expected[i]) return 3;  // 入度表须与期望一致
    if(!load("normal/tasks.csv","invalid/cycle_deps.csv") || g.edgeCount()!=24) return 4;  // 含环数据允许建图
    if(!load("boundary/tasks.csv","boundary/deps.csv") || g.vertexCount()!=1 || g.edgeCount()!=0) return 5;  // 单任务无边边界
    for(const char* s:{"id,name,duration,priority\nA,a,0,1\n","id,name,duration,priority\nA,a,21,1\n","id,name,duration,priority\nA,a,5,11\n","id,name,duration,priority\nA,a,5x,1\n","id,name,duration,priority\nA,a,999999999999,1\n","id,name,duration,priority\nA,a,5,1\nA,b,4,2\n","id,name,duration,priority\n","","bad\n"}) {
        std::istringstream a(s),b("from,to\n"); if(loadTasks(a,b,g,error)||error.empty()||g.vertexCount()!=1||g.task(0).id!="J01") return 6;
    }
    for(const char* s:{"from,to\nA,B\nA,B\n","from,to\nB,C\n","from,to\nA\n"}) {  // 重复边与非法依赖
        std::istringstream a("id,name,duration,priority\nA,a,5,1\nB,b,2,2\n"),b(s); if(loadTasks(a,b,g,error)||error.empty()||g.vertexCount()!=1) return 7;
    }
    TaskGraph moved(std::move(g)); if(g.vertexCount()!=0 || moved.vertexCount()!=1) return 8;  // 移动后源图应为空
    std::cout<<"P1 graph and transaction tests passed\n";
}
