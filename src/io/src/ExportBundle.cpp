#include "ExportBundle.h"
#include <fstream>
#include <iomanip>
#include <locale>
#include <ostream>
#include <vector>

namespace dagflow
{
    void writeCsvField(std::ostream &out, const std::string &value)
    {
        out << '"';
        for (char c : value)
        {
            if (c == '"')
                out << '"';
            out << c;
        }
        out << '"'; // 引号翻倍并包引号
    }
    bool writeGraphCsv(std::ostream &tasks, std::ostream &deps, const TaskGraph &g)
    {
        if (!g.vertexCount())
            return false; // 空图不导出
        tasks << "id,name,duration,priority\n";
        deps << "from,to\n"; // 先写表头
        for (int u = 0; u < g.vertexCount(); ++u)
        {
            const auto &t = g.task(u);
            if (t.id.find_first_of("\r\n") != std::string::npos || t.name.find_first_of("\r\n") != std::string::npos)
                return false; // 字段不能含换行
            writeCsvField(tasks, t.id);
            tasks << ',';
            writeCsvField(tasks, t.name);
            tasks << ',' << t.duration << ',' << t.priority << '\n'; // 每个任务占一行
            std::vector<int> targets;
            for (int e = g.firstEdge(u); e != -1; e = g.nextEdge(e))
                targets.push_back(g.edgeTo(e)); // 收集后继
            // 头插法建边是倒着串的，倒序遍历才能保持原来的后继顺序
            for (auto it = targets.rbegin(); it != targets.rend(); ++it)
            {
                writeCsvField(deps, t.id);
                deps << ',';
                writeCsvField(deps, g.task(*it).id);
                deps << '\n';
            }
        }
        return static_cast<bool>(tasks) && static_cast<bool>(deps); // 两个流都要成功
    }
    bool exportBundle(const std::filesystem::path &folder, const TaskGraph &g, int m, Policy policy, std::string &error)
    {
        namespace fs = std::filesystem;
        error.clear();
        if (!g.vertexCount())
        {
            error = "Load a graph first";
            return false;
        } // 必须先有图
        // m==0 只导出图（含环图也可以）；其余输出都先校验通过才写
        PolicyReview review;
        AdvancedResult a;
        CriticalResult c;
        if (m != 0)
        {
            review = reviewPolicies(g, m, error);
            if (!review.valid)
                return false;
            a = advancedSchedule(g, m, true, false, policy);
            if (!validateResult(g, a, error))
                return false;
            c = criticalPath(g);
            if (!c.valid)
            {
                error = "No valid critical path";
                return false;
            }
        }
        std::error_code ec;
        if (!fs::create_directory(folder, ec))
        {
            error = "Cannot create new export directory";
            return false;
        } // 只能是新建目录
        // 失败时只删本次创建的文件，绝不递归删用户已有内容
        std::vector<fs::path> created; // 记录本次创建的文件
        auto rollback = [&]()
        {for(const auto& p:created){std::error_code ignored;fs::remove(p,ignored);}std::error_code ignored;fs::remove(folder,ignored); };
        auto open = [&](const char *name)
        {auto p=folder/name;created.push_back(p);std::ofstream out(p,std::ios::binary);out.imbue(std::locale::classic());out<<std::setprecision(15);return out; };
        auto close = [](std::ofstream &out)
        {out.close();return static_cast<bool>(out); }; // 关闭并检查状态
        bool ok = false;
        try
        {
            auto tasks = open("tasks.csv"), deps = open("deps.csv");
            ok = tasks && deps && writeGraphCsv(tasks, deps, g);
            const bool t = close(tasks), d = close(deps);
            ok = ok && t && d;
            if (ok && m != 0)
            {
                auto schedule = open("schedule.csv"), metrics = open("metrics.csv"), critical = open("critical.csv"), comparison = open("comparison.csv");
                schedule << "id,cpu,ready,start,finish,wait\n"; // 调度明细表头
                for (int i = 0; i < a.schedule.count; ++i)
                {
                    const auto &s = a.schedule.rows[i];
                    writeCsvField(schedule, g.task(s.vertex).id);
                    schedule << ',' << a.cpu[i] + 1 << ',' << s.ready << ',' << s.start << ',' << s.finish << ',' << s.wait() << '\n';
                }
                metrics << "metric,value\npolicy," << policyName(policy) << "\nprocessors," << m << "\nmakespan," << a.schedule.makespan << "\ntotal_wait," << a.schedule.totalWait << "\naverage_wait," << a.schedule.averageWait() << "\npeak_ready," << a.schedule.peak << "\ncritical_length," << c.duration << "\nlower_bound," << review.bound << "\nutilization," << double(review.work) / (m * double(a.schedule.makespan)) << "\nvalidation,PASS\n";
                critical << "id,earliest,latest,slack,on_selected_path\n"; // 关键路径表头
                std::vector<bool> selected(g.vertexCount(), false);
                for (int i = 0; i < c.pathCount; ++i)
                    selected[c.path[i]] = true; // 标出选中的路径
                for (int u = 0; u < g.vertexCount(); ++u)
                {
                    writeCsvField(critical, g.task(u).id);
                    critical << ',' << c.earliest[u] << ',' << c.latest[u] << ',' << c.latest[u] - c.earliest[u] << ',' << (selected[u] ? 1 : 0) << '\n';
                }
                comparison << "policy,makespan,total_wait,peak_ready,gap,fastest,least_wait\n"; // 策略对比表头
                for (int i = 0; i < 4; ++i)
                {
                    const auto &s = review.scores[i];
                    comparison << policyName(s.policy) << ',' << s.makespan << ',' << s.wait << ',' << s.peak << ',' << s.makespan - review.bound << ',' << (i == review.fastest ? 1 : 0) << ',' << (i == review.leastWait ? 1 : 0) << '\n';
                }
                const bool x = close(schedule), y = close(metrics), z = close(critical), w = close(comparison);
                ok = x && y && z && w; // 四个文件都要关好
            }
        }
        catch (const std::exception &e)
        {
            rollback();
            error = e.what();
            return false;
        } // 异常也要回滚
        if (!ok)
        {
            rollback();
            error = "Export write failed";
            return false;
        }
        return true;
    }
}
