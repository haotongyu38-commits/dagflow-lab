#pragma once // 防止重复包含
#include "structures/TaskGraph.h"
#include <memory>
namespace dagflow
{
    struct TopologyResult
    {                                 // 拓扑排序结果
        std::unique_ptr<int[]> order; // 排好的顶点下标序列
        int count = 0;                // 实际排出了几个
        bool acyclic = false;         // count 等于总数才无环
    };
    TopologyResult topologicalSort(const TaskGraph &graph); // Kahn 拓扑排序入口，图只读
}
