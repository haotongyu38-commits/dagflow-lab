#pragma once
#include "TaskGraph.h"
#include <cstdint>
namespace dagflow {
enum class Policy { Priority, FIFO, Shortest, Critical };
inline const char* policyName(Policy p) {
    switch(p) {
        case Policy::Priority: return "Priority";
        case Policy::FIFO: return "FIFO";
        case Policy::Shortest: return "Shortest";
        case Policy::Critical: return "Critical";
    }
    return "Unknown";
}
// Keys are fixed before a task enters the queue and never change while queued.
struct ReadyOrder {
    Policy policy=Policy::Priority;
    const std::int64_t* ready=nullptr;
    const std::int64_t* rank=nullptr;
    bool better(const TaskGraph& g,int a,int b) const {
        if(policy==Policy::FIFO && ready[a]!=ready[b]) return ready[a]<ready[b];
        if(policy==Policy::Shortest && g.task(a).duration!=g.task(b).duration) return g.task(a).duration<g.task(b).duration;
        if(policy==Policy::Critical && rank[a]!=rank[b]) return rank[a]>rank[b];
        if(policy==Policy::Priority && g.task(a).priority!=g.task(b).priority) return g.task(a).priority<g.task(b).priority;
        return a<b;
    }
};
}
