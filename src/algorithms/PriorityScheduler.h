#pragma once
#include "structures/TaskGraph.h"
#include <cstdint>
#include <iosfwd>
namespace dagflow {
using Time=std::int64_t;
struct ScheduledTask { int vertex=-1; Time ready=0,start=0,finish=0; Time wait() const {return start-ready;} };
struct ScheduleResult {
    std::unique_ptr<ScheduledTask[]> rows;
    int count=0,peak=0;
    Time makespan=0,totalWait=0;
    bool valid=false;
    double averageWait() const { return count?static_cast<double>(totalWait)/count:0; }
};
ScheduleResult prioritySchedule(const TaskGraph& g);
// Returns row indices, sorted by decreasing wait, then input order.
std::unique_ptr<int[]> sortByWait(const ScheduleResult& s);
void printSchedule(std::ostream& out,const TaskGraph& g,const ScheduleResult& s);
void printStatistics(std::ostream& out,const TaskGraph& g,const ScheduleResult& s);
void printTaskQuery(std::ostream& out,const TaskGraph& g,const ScheduleResult& s,const std::string& id);
void printInterval(std::ostream& out,const TaskGraph& g,const ScheduleResult& s,Time begin,Time end);
bool saveSchedule(std::ostream& out,const TaskGraph& g,const ScheduleResult& s);
}
