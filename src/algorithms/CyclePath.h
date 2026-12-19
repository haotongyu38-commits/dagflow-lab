#pragma once
#include "structures/TaskGraph.h"
#include <vector>

namespace dagflow {
// 找出一条环上的顶点序列（首尾重复起点，便于看出闭合）；无环则返回空。
// 用迭代式 DFS 加三色标记，长链也不会把递归栈撑爆。
std::vector<int> cyclePath(const TaskGraph& g);
}
