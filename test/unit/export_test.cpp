#include "io/ExportBundle.h"
#include "io/TaskLoader.h"
#include "structures/GraphEditor.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace dagflow;
int main(int argc,char** argv) {
    if(argc!=3)return 1;  // 参数个数不对
    namespace fs=std::filesystem;
    const fs::path data=argv[1],root=fs::path(argv[2])/"p5_export_test";  // 测试目录名固定
    std::error_code ec;if(!fs::create_directory(root,ec))return 2;  // 目录须新建成功
    struct Cleanup{fs::path p;~Cleanup(){std::error_code e;fs::remove_all(p,e);}} cleanup{root};  // 退出自动删目录
    TaskGraph g;std::string error;
    std::ifstream t(data/"normal/tasks.csv"),d(data/"normal/deps.csv");if(!loadTasks(t,d,g,error))return 3;  // 读入正式示意数据
    auto r=reviewPolicies(g,2,error);if(!r.valid||r.bound!=36||r.scores[r.fastest].policy!=Policy::FIFO||r.scores[r.leastWait].policy!=Policy::Priority)return 4;
    if(!exportBundle(root/"result",g,2,Policy::Critical,error))return 5;  // 导出一份完整 bundle
    auto read=[&](const char* name){std::ifstream f(root/"result"/name);std::ostringstream s;s<<f.rdbuf();return s.str();};
    auto metrics=read("metrics.csv");if(metrics.find("makespan,36\n")==std::string::npos||metrics.find("validation,PASS\n")==std::string::npos||read("comparison.csv").find("FIFO,36,5,")==std::string::npos)return 6;
    if(exportBundle(root/"result",g,1,Policy::Priority,error)||read("metrics.csv")!=metrics)return 7;  // 再导出不许覆盖旧结果
    if(!editTask(g,EditKind::Replace,"J01",{"J,\"1","中文,\"任务",5,1},error))return 8;  // 换成含逗号引号的名字
    if(!exportBundle(root/"graph",g,0,Policy::Priority,error))return 9;  // 0 台只导图
    TaskGraph loaded;std::ifstream a(root/"graph/tasks.csv"),b(root/"graph/deps.csv");if(!loadTasks(a,b,loaded,error)||loaded.vertexCount()!=g.vertexCount()||loaded.edgeCount()!=g.edgeCount())return 10;
    for(int i=0;i<g.vertexCount();++i){if(g.task(i).id!=loaded.task(i).id||g.task(i).name!=loaded.task(i).name||g.task(i).duration!=loaded.task(i).duration||g.task(i).priority!=loaded.task(i).priority||g.inDegree(i)!=loaded.inDegree(i))return 11;int x=g.firstEdge(i),y=loaded.firstEdge(i);while(x!=-1&&y!=-1){if(g.edgeTo(x)!=loaded.edgeTo(y))return 12;x=g.nextEdge(x);y=loaded.nextEdge(y);}if(x!=y)return 13;}
    if(!editDependency(g,EditKind::Add,"","","J15","J,\"1",error)||exportBundle(root/"cycle_result",g,2,Policy::Priority,error)||fs::exists(root/"cycle_result"))return 14;
    if(!exportBundle(root/"cycle_graph",g,0,Policy::Priority,error))return 15;  // 含环也允许只导图
    if(exportBundle(root/"invalid",g,9,Policy::Priority,error)||fs::exists(root/"invalid"))return 16;  // 9 台非法且不留目录
    std::cout<<"P5 export round trip and recommendation checks passed\n";
}
