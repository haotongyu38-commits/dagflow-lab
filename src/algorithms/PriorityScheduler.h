#pragma once
#include "structures/TaskGraph.h"
#include <cstdint>
#include <iosfwd>
namespace dagflow
{
    using Time = std::int64_t; // 时间统一用 64 位整数
    struct ScheduledTask
    {
        int vertex = -1;
        Time ready = 0, start = 0, finish = 0;
        Time wait() const { return start - ready; }
    };
    struct ScheduleResult
    {
        std::unique_ptr<ScheduledTask[]> rows;                                                    // 每个任务一行，按执行顺序
        int count = 0, peak = 0;                                                                  // 已排任务数与就绪峰值
        Time makespan = 0, totalWait = 0;                                                         // 总工期与等待之和
        bool valid = false;                                                                       // 全部排上才是 true
        double averageWait() const { return count ? static_cast<double>(totalWait) / count : 0; } // 平均等待，除零返回 0
    };
    ScheduleResult prioritySchedule(const TaskGraph &g); // 串行优先级调度入口
    // 按等待时间从大到小排，等待相同保持输入顺序
    std::unique_ptr<int[]> sortByWait(const ScheduleResult &s);                                                 // 返回按等待降序的行下标
    void printSchedule(std::ostream &out, const TaskGraph &g, const ScheduleResult &s);                         // 打印时间轴与汇总
    void printStatistics(std::ostream &out, const TaskGraph &g, const ScheduleResult &s);                       // 统计与等待排名
    void printTaskQuery(std::ostream &out, const TaskGraph &g, const ScheduleResult &s, const std::string &id); // 查询单个任务的前驱后继
    void printInterval(std::ostream &out, const TaskGraph &g, const ScheduleResult &s, Time begin, Time end);   // 查询区间内的任务
    bool saveSchedule(std::ostream &out, const TaskGraph &g, const ScheduleResult &s);                          // 保存为 CSV 文件
}
