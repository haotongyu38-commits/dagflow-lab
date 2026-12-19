#include "TaskLoader.h"
#include "CsvReader.h"
#include <charconv>
#include <limits>
#include <ostream>
namespace dagflow {
namespace {
bool number(const std::string& s, int& v) {
    auto r=std::from_chars(s.data(),s.data()+s.size(),v);  // 整串都必须是数字
    return r.ec==std::errc{} && r.ptr==s.data()+s.size();  // 不能有尾随字符
}
bool blank(const std::string& s) { return s.find_first_not_of(" \t\r\n") == std::string::npos; }  // 全是空白也算空
}
bool loadTasks(std::istream& tasks, std::istream& deps, TaskGraph& graph, std::string& error) {
    std::vector<CsvRow> t,d;
    if (!readCsv(tasks,t,error)) { error="tasks.csv: "+error; return false; }  // 报错带文件名前缀
    if (!readCsv(deps,d,error)) { error="deps.csv: "+error; return false; }
    auto fail=[&](const char* file,std::size_t line,const std::string& why) { error=std::string(file)+": line "+std::to_string(line)+": "+why; return false; };
    if (t[0].fields!=std::vector<std::string>{"id","name","duration","priority"}) return fail("tasks.csv",1,"invalid header");  // 表头必须一致
    if (d[0].fields!=std::vector<std::string>{"from","to"}) return fail("deps.csv",1,"invalid header");  // 依赖表头
    if (t.size()<2 || t.size()-1>static_cast<std::size_t>(std::numeric_limits<int>::max()) || d.size()-1>static_cast<std::size_t>(std::numeric_limits<int>::max())) return fail("tasks.csv",1,"invalid graph size");
    TaskGraph next(static_cast<int>(t.size()-1),static_cast<int>(d.size()-1));  // 先建临时图
    for (std::size_t i=1;i<t.size();++i) {
        const auto& f=t[i].fields; Task x;
        if (f.size()!=4 || blank(f[0]) || blank(f[1]) || !number(f[2],x.duration) || !number(f[3],x.priority)) return fail("tasks.csv",t[i].line,"invalid task fields");
        x.id=f[0]; x.name=f[1];  // 编号与名称
        if (!next.addTask(x)) return fail("tasks.csv",t[i].line,"duplicate ID or out-of-range duration/priority: "+x.id);  // id 重复或时长/优先级越界
    }
    for (std::size_t i=1;i<d.size();++i) {
        const auto& f=d[i].fields;
        if (f.size()!=2) return fail("deps.csv",d[i].line,"expected two fields");  // 必须正好两列
        int u=next.findTask(f[0]),v=next.findTask(f[1]);  // 两端任务都要存在
        if (u<0 || v<0) return fail("deps.csv",d[i].line,"unknown task: "+(u<0?f[0]:f[1]));
        if (!next.addDependency(u,v)) return fail("deps.csv",d[i].line,"duplicate dependency");  // 重复依赖拒绝
    }
    graph.swap(next); error.clear(); return true;  // 全部成功才换入新图
}
void printGraph(std::ostream& out,const TaskGraph& g) {
    out<<"Vertices: "<<g.vertexCount()<<"\nEdges: "<<g.edgeCount()<<'\n';
    for (int i=0;i<g.vertexCount();++i) {
        out<<g.task(i).id<<" indegree="<<g.inDegree(i)<<" ->";
        for (int j=g.firstEdge(i);j!=-1;j=g.nextEdge(j)) out<<' '<<g.task(g.edgeTo(j)).id;
        out<<'\n';
    }
}
}
