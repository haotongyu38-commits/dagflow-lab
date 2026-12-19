#pragma once
#include "PriorityScheduler.h"
#include "structures/ReadyOrder.h"
#include <cstdint>
#include <iosfwd>
#include <memory>

namespace dagflow
{
    // 多处理器调度的结果：在串行结果的基础上多了"用了哪台机器"和取最优耗时
    struct AdvancedResult
    {
        ScheduleResult schedule;
        std::unique_ptr<int[]> cpu; // 按调度行号索引，机器编号从 0 开始
        int processors = 0;
        Policy policy = Policy::Priority;
        std::int64_t popNs = 0;  // 所有 pop 累计耗时，E1 比较堆与有序表用
    };
    // 计算每个任务的尾秩（到终点最长依赖链的长度）；有环返回空指针
    std::unique_ptr<Time[]> bottomRanks(const TaskGraph &g);
    // 多处理器调度入口：heap 为真用堆、否则用有序表；measure 决定是否统计 pop 耗时
    AdvancedResult advancedSchedule(const TaskGraph &g, int processors, bool heap = true, bool measure = false, Policy policy = Policy::Priority);
    // 关键路径（AOE）结果
    struct CriticalResult
    {
        bool valid = false;
        Time duration = 0;  // 关键路径长度，即理论工期
        std::unique_ptr<Time[]> earliest, latest; // 按顶点存最早开始 ES 与最晚开始 LS
        std::unique_ptr<int[]> path;  // 一条关键路径上的任务下标
        int pathCount = 0, criticalCount = 0;  // 路径长度与关键任务总数
    };
    // AOE 关键路径：算理论工期、每个任务的 ES/LS/松弛，并给出一条关键路径
    CriticalResult criticalPath(const TaskGraph &g);
    // 打印并行调度结果
    void printAdvanced(std::ostream &out, const TaskGraph &g, const AdvancedResult &a);
    // 打印关键路径结果
    void printCritical(std::ostream &out, const TaskGraph &g, const CriticalResult &r);
}
