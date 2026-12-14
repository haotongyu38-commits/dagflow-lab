#pragma once
#include "structures/TaskGraph.h"
#include <iosfwd>
namespace dagflow {
bool loadTasks(std::istream& tasks, std::istream& deps, TaskGraph& graph, std::string& error);
void printGraph(std::ostream& out, const TaskGraph& graph);
}
