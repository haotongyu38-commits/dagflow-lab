#include "structures/GraphEditor.h"
#include "algorithms/AdvancedScheduler.h"
#include "io/TaskLoader.h"
#include <sstream>
#include <iostream>
using namespace dagflow;
int main() {
    TaskGraph g;std::string err;
    std::istringstream t("id,name,duration,priority\nA,a,2,1\nB,b,3,2\nC,c,4,3\n"),d("from,to\nA,B\nB,C\nA,C\n");
    if(!loadTasks(t,d,g,err)) return 1;
    if(!editTask(g,EditKind::Add,"",{"D","d",1,1},err)||g.vertexCount()!=4||g.edgeCount()!=3) return 2;
    if(editTask(g,EditKind::Add,"",{"A","a",1,1},err)||g.vertexCount()!=4||err.empty()) return 3;
    if(!editTask(g,EditKind::Replace,"B",{"X","x",5,4},err)||g.findTask("X")!=1||g.findTask("B")!=-1||g.inDegree(1)!=1||g.inDegree(2)!=2) return 4;
    if(editTask(g,EditKind::Replace,"X",{"C","x",5,4},err)||g.findTask("X")!=1) return 5;
    if(!editDependency(g,EditKind::Add,"","","D","X",err)||g.edgeCount()!=4||g.inDegree(1)!=2) return 6;
    if(editDependency(g,EditKind::Replace,"D","X","A","X",err)||g.edgeCount()!=4||g.inDegree(1)!=2) return 7;
    if(!editDependency(g,EditKind::Replace,"D","X","D","C",err)||g.inDegree(1)!=1||g.inDegree(2)!=3) return 8;
    if(!editDependency(g,EditKind::Remove,"A","C","","",err)||g.inDegree(2)!=2) return 9;
    if(!editTask(g,EditKind::Remove,"X",{},err)||g.vertexCount()!=3||g.edgeCount()!=1||g.inDegree(g.findTask("C"))!=1) return 10;
    auto s=advancedSchedule(g,2);if(!s.schedule.valid||s.schedule.makespan!=5) return 11;
    if(!editDependency(g,EditKind::Add,"","","C","D",err)||advancedSchedule(g,2).schedule.valid) return 12;
    if(!editDependency(g,EditKind::Remove,"C","D","","",err)||!criticalPath(g).valid) return 13;
    if(editDependency(g,EditKind::Remove,"A","C","","",err)||g.edgeCount()!=1) return 14;
    if(!editTask(g,EditKind::Remove,"D",{},err)||!editTask(g,EditKind::Remove,"A",{},err)||editTask(g,EditKind::Remove,"C",{},err)||g.vertexCount()!=1) return 15;
    std::cout<<"P4 transactional edit and rescheduling tests passed\n";
}
