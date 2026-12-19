#pragma once
#include "AdvancedScheduler.h"
#include <cstdint>
#include <vector>

namespace dagflow
{
    enum class Shape
    {
        Chain,
        Wide,
        Layered
    };                              // 三种测试图形状
    const char *shapeName(Shape s); // 形状名（打印用）
    // 生成 n 个任务的合成 DAG。分层形状里每个顶点依赖前一层最多三个不同顶点
    TaskGraph generateDag(int n, Shape shape, std::uint32_t seed);
    // 比较两份调度结果是否逐字段相同（堆与有序表必须完全一致）
    bool equalSchedules(const AdvancedResult &a, const AdvancedResult &b);
    struct Samples
    {
        double median = 0, p95 = 0;
    };                                        // 中位数与 p95
    Samples summarize(std::vector<double> v); // 取中位数与 p95
    struct BenchmarkResult
    {
        int tasks = 0, edges = 0, peak = 0;
        Time makespan = 0;
        Samples build, list, heap, listPop, heapPop;
    };
    // 基准测试：建图、有序表调度、堆调度各跑 repeats 次，另单独统计取最值的耗时
    BenchmarkResult benchmark(int n, Shape shape, std::uint32_t seed, int repeats = 11);
}
