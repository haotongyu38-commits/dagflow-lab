#include "io/ExportBundle.h"
#include "io/TaskLoader.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <numeric>
#include <random>
using namespace dagflow;
int main(int argc,char** argv){
    if(argc!=2)return 1;  // 缺输出根目录
    namespace fs=std::filesystem;
    fs::path root=argv[1];std::error_code ec;
    if(!fs::create_directory(root,ec))return 2;  // 目录须尚不存在
    std::mt19937 rng(20261215);int exported=0;  // 固定种子便于复现
    for(int trial=0;trial<20;++trial){
        int n=1+int(rng()%30);TaskGraph g(n,n*(n-1)/2);std::vector<int> order(n);std::iota(order.begin(),order.end(),0);std::shuffle(order.begin(),order.end(),rng);
        for(int i=0;i<n;++i)if(!g.addTask({"T,"+std::to_string(i),"中文 😀 \"任务\"",1+int(rng()%20),1+int(rng()%10)}))return 3;  // 编号与名称含逗号、引号
        for(int u=0;u<n;++u)for(int v=u+1;v<n;++v)if(rng()%10<static_cast<unsigned>(trial%10)&&!g.addDependency(order[u],order[v]))return 4;
        for(int m:{1,2,3,8})for(auto p:{Policy::Priority,Policy::FIFO,Policy::Shortest,Policy::Critical}){  // 四种台数乘四种策略
            auto folder=root/(std::to_string(trial)+"_"+std::to_string(m)+"_"+policyName(p));std::string error;  // 每个组合一个目录
            if(!exportBundle(folder,g,m,p,error)){std::cerr<<error<<'\n';return 5;}  // 导出失败打原因
            TaskGraph copy;std::ifstream a(folder/"tasks.csv"),b(folder/"deps.csv");if(!loadTasks(a,b,copy,error)||copy.vertexCount()!=n||copy.edgeCount()!=g.edgeCount())return 6;
            for(int u=0;u<n;++u){if(copy.task(u).id!=g.task(u).id||copy.task(u).name!=g.task(u).name||copy.task(u).duration!=g.task(u).duration||copy.task(u).priority!=g.task(u).priority||copy.inDegree(u)!=g.inDegree(u))return 7;int x=g.firstEdge(u),y=copy.firstEdge(u);while(x!=-1&&y!=-1){if(g.edgeTo(x)!=copy.edgeTo(y))return 8;x=g.nextEdge(x);y=copy.nextEdge(y);}if(x!=y)return 9;}
            ++exported;  // 累计成功导出数
        }
    }
    std::cout<<exported<<" C++ export bundles and graph round trips passed\n";return 0;  // 全部用例通过
}
