#include "algorithms/AdvancedScheduler.h"
#include <algorithm>
#include <iostream>
#include <numeric>
#include <random>
#include <vector>
using namespace dagflow;
using EdgePair=std::pair<int,int>;
static void check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}  // 断言失败即抛异常
static void verify(const std::vector<int>& dur,const std::vector<int>& pri,const std::vector<EdgePair>& edges){
    const int n=static_cast<int>(dur.size());TaskGraph g(n,static_cast<int>(edges.size()));  // 合成图对象
    for(int i=0;i<n;++i)check(g.addTask({std::to_string(i),"synthetic",dur[i],pri[i]}),"task insertion");
    std::vector<std::vector<int>> pred(n);for(auto [u,v]:edges){check(g.addDependency(u,v),"edge insertion");pred[v].push_back(u);}
    // Independent repeated relaxation; arbitrary input order, no Kahn or AOE code.
    std::vector<Time> es(n),rank(dur.begin(),dur.end());  // 独立松弛用的数组
    for(int pass=0;pass<n;++pass)for(auto [u,v]:edges){es[v]=std::max(es[v],es[u]+dur[u]);rank[u]=std::max(rank[u],dur[u]+rank[v]);}
    const Time cp=*std::max_element(rank.begin(),rank.end());auto c=criticalPath(g);  // 参考工期与实现结果
    check(c.valid&&c.duration==cp,"AOE duration");Time pathLength=0;  // 关键路径工期须相等
    for(int i=0;i<n;++i)check(c.earliest[i]==es[i]&&c.latest[i]==cp-rank[i],"AOE earliest/latest");  // 最早与最迟须一致
    for(int i=0;i<c.pathCount;++i){int u=c.path[i];pathLength+=dur[u];if(i)check(std::find(edges.begin(),edges.end(),EdgePair{c.path[i-1],u})!=edges.end(),"AOE disconnected path");}check(pathLength==cp,"AOE path length");
    for(int m:{1,2,3,8})for(auto p:{Policy::Priority,Policy::FIFO,Policy::Shortest,Policy::Critical}){  // 多机器多策略组合
        // Independent integer-tick simulator, scanning every task rather than using an event queue.
        std::vector<Time> finish(n,-1),cpu(m);std::vector<ScheduledTask> rows;std::vector<int> resource;  // 独立模拟器状态
        Time now=0,wait=0;int peak=0;  // 时钟、总等待与峰值
        for(;static_cast<int>(rows.size())<n;++now){  // 按整数时钟推进
            std::vector<std::pair<Time,int>> ready;std::vector<Time> release(n);
            for(int u=0;u<n;++u)if(finish[u]<0){bool ok=true;for(int v:pred[u]){if(finish[v]<0||finish[v]>now){ok=false;break;}release[u]=std::max(release[u],finish[v]);}if(ok){Time key=p==Policy::Priority?pri[u]:p==Policy::FIFO?release[u]:p==Policy::Shortest?dur[u]:-rank[u];ready.emplace_back(key,u);}}
            peak=std::max(peak,static_cast<int>(ready.size()));std::sort(ready.begin(),ready.end());std::size_t i=0;  // 记录就绪峰值
            for(int k=0;k<m&&i<ready.size();++k)if(cpu[k]<=now){int u=ready[i++].second;finish[u]=cpu[k]=now+dur[u];rows.push_back({u,release[u],now,finish[u]});resource.push_back(k);wait+=now-release[u];}
        }
        Time makespan=*std::max_element(finish.begin(),finish.end());  // 参考总工期
        for(bool heap:{false,true}){auto a=advancedSchedule(g,m,heap,false,p);const auto& s=a.schedule;check(s.valid&&s.count==n&&s.makespan==makespan&&s.totalWait==wait&&s.peak==peak,"summary mismatch");for(int i=0;i<n;++i){const auto& x=s.rows[i];const auto& y=rows[i];check(x.vertex==y.vertex&&x.ready==y.ready&&x.start==y.start&&x.finish==y.finish&&a.cpu[i]==resource[i],"schedule mismatch");}}
    }
}
int main(){try{
    std::mt19937 rng(20261214);int graphs=0;  // 统计比较过的图数
    // All 2^10 forward-edge subsets on 5 vertices, with a fixed nontrivial permutation.
    const std::vector<int> perm={3,0,4,1,2};  // 固定顶点排列
    for(int mask=0;mask<1024;++mask){std::vector<EdgePair> edges;int bit=0;for(int u=0;u<5;++u)for(int v=u+1;v<5;++v,++bit)if(mask&(1<<bit))edges.emplace_back(perm[u],perm[v]);verify({1,2,3,2,1},{2,1,2,1,3},edges);++graphs;}
    for(int trial=0;trial<150;++trial){int n=1+int(rng()%40);std::vector<int> order(n),dur(n),pri(n);std::iota(order.begin(),order.end(),0);std::shuffle(order.begin(),order.end(),rng);for(int i=0;i<n;++i){dur[i]=1+int(rng()%20);pri[i]=1+int(rng()%10);}std::vector<EdgePair> edges;for(int u=0;u<n;++u)for(int v=u+1;v<n;++v)if(rng()%10<static_cast<unsigned>(trial%10))edges.emplace_back(order[u],order[v]);verify(dur,pri,edges);++graphs;}
    // 100k chain and wide, exercise >32-bit waits without quadratic list insertion.
    constexpr int n=100000;  // 十万规模压测
    for(bool chain:{true,false}){TaskGraph g(n,chain?n-1:0);for(int i=0;i<n;++i)check(g.addTask({std::to_string(i),"stress",20,1}),"stress add");if(chain)for(int i=0;i<n-1;++i)check(g.addDependency(i,i+1),"stress edge");auto c=criticalPath(g);check(c.valid&&c.duration==(chain?Time(n)*20:20),"large AOE");auto a=advancedSchedule(g,1);check(a.schedule.valid&&a.schedule.count==n&&a.schedule.makespan==Time(n)*20&&a.schedule.totalWait==(chain?0:Time(20)*n*(n-1)/2),"large schedule");std::cout<<(chain?"chain":"wide")<<" "<<n<<" makespan="<<a.schedule.makespan<<" wait="<<a.schedule.totalWait<<'\n';}
    std::cout<<graphs<<" graphs; "<<graphs*32<<" independent schedule comparisons passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
