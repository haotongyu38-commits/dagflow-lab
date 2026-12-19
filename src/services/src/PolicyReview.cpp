#include "PolicyReview.h"
#include <ostream>

namespace dagflow
{
    PolicyReview reviewPolicies(const TaskGraph &g, int m, std::string &error)
    {
        PolicyReview r;
        error.clear();
        if (m < 1 || m > 8)
        {
            error = "Invalid processor count";
            return r;
        } // 处理器数范围
        auto c = criticalPath(g);
        if (!c.valid)
        {
            error = "No valid DAG";
            return r;
        } // 有环就没有关键路径
        r.processors = m;
        for (int i = 0; i < g.vertexCount(); ++i)
            r.work += g.task(i).duration;                     // 汇总总工作量
        r.bound = std::max(c.duration, (r.work + m - 1) / m); // 下界取两者较大
        int i = 0;
        for (auto p : {Policy::Priority, Policy::FIFO, Policy::Shortest, Policy::Critical})
        { // 四种策略各跑一遍
            auto a = advancedSchedule(g, m, true, false, p);
            if (!validateResult(g, a, error))
                return r; // 每个结果都校验
            const auto &s = a.schedule;
            r.scores[i] = {p, s.makespan, s.totalWait, s.peak};
            const auto &f = r.scores[r.fastest];
            const auto &w = r.scores[r.leastWait];
            if (s.makespan < f.makespan || (s.makespan == f.makespan && s.totalWait < f.wait))
                r.fastest = i; // 工期短优先，平手看等待
            if (s.totalWait < w.wait || (s.totalWait == w.wait && s.makespan < w.makespan))
                r.leastWait = i; // 等待少优先，平手看工期
            ++i;
        }
        r.valid = true;
        return r; // 全部通过才有效
    }
    void printReview(std::ostream &out, const PolicyReview &r)
    {
        if (!r.valid)
            return;
        out << "Lower bound: " << r.bound << "\nPolicy | makespan | total wait | peak ready | utilization (%) | gap | validation\n";
        for (const auto &s : r.scores)
            out << policyName(s.policy) << " | " << s.makespan << " | " << s.wait << " | " << s.peak << " | " << 100.0 * r.work / (r.processors * static_cast<double>(s.makespan)) << " | " << s.makespan - r.bound << " | PASS\n";
        out << "Recommend shortest makespan: " << policyName(r.scores[r.fastest].policy) << "\nRecommend least total wait: " << policyName(r.scores[r.leastWait].policy) << "\nBest among tested policies only; not a general optimum guarantee.\n";
    }
}
