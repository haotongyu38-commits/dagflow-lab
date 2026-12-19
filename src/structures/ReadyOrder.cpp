#include "ReadyOrder.h"

namespace dagflow {
const char* policyName(Policy p) {
    switch(p) {
        case Policy::Priority: return "Priority";  // 优先级：数值小更优
        case Policy::FIFO: return "FIFO";  // 先来先服务：就绪早更优
        case Policy::Shortest: return "Shortest";  // 工期短者更优
        case Policy::Critical: return "Critical";  // 关键路径：尾秩大更优
    }
    return "Unknown";
}
bool ReadyOrder::better(const TaskGraph& g,int a,int b) const {
    if(policy==Policy::FIFO && ready[a]!=ready[b]) return ready[a]<ready[b];  // 就绪早者更优
    if(policy==Policy::Shortest && g.task(a).duration!=g.task(b).duration) return g.task(a).duration<g.task(b).duration;
    if(policy==Policy::Critical && rank[a]!=rank[b]) return rank[a]>rank[b];  // 尾秩大者更优
    if(policy==Policy::Priority && g.task(a).priority!=g.task(b).priority) return g.task(a).priority<g.task(b).priority;
    return a<b;  // 兜底保证严格全序
}
}
