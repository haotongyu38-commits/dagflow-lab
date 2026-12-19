#pragma once
#include "structures/TaskGraph.h"
#include <iosfwd>
namespace dagflow {
bool loadTasks(std::istream& tasks, std::istream& deps, TaskGraph& graph, std::string& error);  // 失败保留旧图
void printGraph(std::ostream& out, const TaskGraph& graph);  // 打印顶点与邻接表
}
