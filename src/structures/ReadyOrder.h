#pragma once
#include "TaskGraph.h"
#include <cstdint>

namespace dagflow {
enum class Policy { Priority, FIFO, Shortest, Critical };  // 四种就绪调度策略
const char* policyName(Policy p);  // 策略名（打印与导出用）
// 比较依据在任务入队前就固定，排队期间不再变化
struct ReadyOrder {
    Policy policy=Policy::Priority;
    const std::int64_t* ready=nullptr;  // 就绪时间表，FIFO 用
    const std::int64_t* rank=nullptr;  // 尾秩表，Critical 用
    bool better(const TaskGraph& g,int a,int b) const;  // a 是否比 b 更该先做
};
}
