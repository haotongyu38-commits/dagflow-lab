#pragma once
#include "ResultValidator.h"
#include <array>
#include <iosfwd>
#include <string>

namespace dagflow
{
    struct PolicyScore
    {
        Policy policy = Policy::Priority;
        Time makespan = 0, wait = 0;
        int peak = 0;
    }; // 一种策略的成绩
    struct PolicyReview
    {
        bool valid = false;
        Time work = 0, bound = 0;
        int processors = 0;
        std::array<PolicyScore, 4> scores{};
        int fastest = 0, leastWait = 0;
    };
    // 四种策略各跑一遍并逐个校验，给出理论下界与推荐策略（只保证测过的四种里最好）
    PolicyReview reviewPolicies(const TaskGraph &g, int m, std::string &error);
    // 打印策略比较结论
    void printReview(std::ostream &out, const PolicyReview &r);
}
