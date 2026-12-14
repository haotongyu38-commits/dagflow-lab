#pragma once
#include "structures/TaskGraph.h"
#include <memory>
namespace dagflow {
struct TopologyResult {
    std::unique_ptr<int[]> order;
    int count=0;
    bool acyclic=false;
};
TopologyResult topologicalSort(const TaskGraph& graph);
}
