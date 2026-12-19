#include "services/ResultValidator.h"
#include "services/Benchmark.h"
#include <iostream>
using namespace dagflow;
int main() {
    // Exercise the independent verifier at a scale that the old quadratic replay could not handle comfortably.
    std::string error;int verified=0;  // 统计已校验结果数
    for(auto shape:{Shape::Chain,Shape::Wide,Shape::Layered}) {  // 三种图形态
        auto g=generateDag(100000,shape,20261214);  // 十万任务随机图
        for(int m:{1,2,8}) for(auto p:{Policy::Priority,Policy::FIFO,Policy::Shortest,Policy::Critical}) {  // 多机器多策略组合
            auto a=advancedSchedule(g,m,true,false,p);  // 用堆容器调度
            if(!validateResult(g,a,error)){std::cerr<<shapeName(shape)<<' '<<m<<' '<<policyName(p)<<": "<<error<<'\n';return 1;}  // 独立校验须通过
            ++verified;
            if(m==2&&p==Policy::Priority) {  // 只对一组做变异测试
                ++a.schedule.peak;if(validateResult(g,a,error))return 2;--a.schedule.peak;  // 篡改峰值须被发现
                auto start=a.schedule.rows[0].start;auto finish=a.schedule.rows[0].finish;  // 记录原始时序
                ++a.schedule.rows[0].start;++a.schedule.rows[0].finish;  // 整体平移该行时序
                if(validateResult(g,a,error))return 3;  // 篡改时序须被发现
                a.schedule.rows[0].start=start;a.schedule.rows[0].finish=finish;  // 还原原始时序
            }
        }
    }
    std::cout<<verified<<" 100000-task results independently verified; mutations rejected\n";
}
