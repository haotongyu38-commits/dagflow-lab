#include "services/ResultValidator.h"
#include "services/Benchmark.h"
#include <iostream>
using namespace dagflow;
int main() {
    // Exercise the independent verifier at a scale that the old quadratic replay could not handle comfortably.
    std::string error;int verified=0;
    for(auto shape:{Shape::Chain,Shape::Wide,Shape::Layered}) {
        auto g=generateDag(100000,shape,20261214);
        for(int m:{1,2,8}) for(auto p:{Policy::Priority,Policy::FIFO,Policy::Shortest,Policy::Critical}) {
            auto a=advancedSchedule(g,m,true,false,p);
            if(!validateResult(g,a,error)){std::cerr<<shapeName(shape)<<' '<<m<<' '<<policyName(p)<<": "<<error<<'\n';return 1;}
            ++verified;
            if(m==2&&p==Policy::Priority) {
                ++a.schedule.peak;if(validateResult(g,a,error))return 2;--a.schedule.peak;
                auto start=a.schedule.rows[0].start;auto finish=a.schedule.rows[0].finish;
                ++a.schedule.rows[0].start;++a.schedule.rows[0].finish;
                if(validateResult(g,a,error))return 3;
                a.schedule.rows[0].start=start;a.schedule.rows[0].finish=finish;
            }
        }
    }
    std::cout<<verified<<" 100000-task results independently verified; mutations rejected\n";
}
