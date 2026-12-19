#pragma once
#include "AdvancedScheduler.h"
#include <string>

namespace dagflow
{
    // 独立校验器：用 STL 的 set 重新重放一遍并行调度，逐条核对提交的结果。
    // 故意不复用生产代码的堆/有序表，避免"用同样错的逻辑自己批改自己"。m<=8 时 O(e+n log n)。
    bool validateResult(const TaskGraph &g, const AdvancedResult &a, std::string &error);
}
