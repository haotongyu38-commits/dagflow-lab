#include "io/TaskLoader.h"
#include "io/ExportBundle.h"
#include <sstream>
#include <iostream>
#include <vector>
using namespace dagflow;
static void check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}  // 断言失败即抛异常
int main(){try{
    const std::string header="id,name,duration,priority\n";TaskGraph g;std::string error;  // 表头与复用的图对象
    auto load=[&](const std::string& a,const std::string& b){std::istringstream t(a),d(b);return loadTasks(t,d,g,error);};  // 从字符串载入图
    check(load(header+"keep,原始任务,2,1\n","from,to\n"),"baseline");  // 基准图须载入成功
    const std::vector<std::string> invalid={"A,with\rCR,2,1\n","A,name,2,1\r",std::string("A,nul\0name,2,1\n",15),"A,\xC0\xAF,2,1\n","A,\xED\xA0\x80,2,1\n","A,\xF4\x90\x80\x80,2,1\n","A,\xE2\x82,2,1\n","A,\x80,2,1\n","A,\xF5\x80\x80\x80,2,1\n","A,\xE0\x80\x80,2,1\n","A,\xF0\x80\x80\x80,2,1\n","A,\"line\nfeed\",2,1\n","A,\"unclosed,2,1\n","A,\"closed\"x,2,1\n","A,x,21,1\n","A,x,1,11\n","A,x,999999999999,1\n","A,x,1,1\nA,y,1,1\n"};
    int rejected=0;  // 统计被拒绝样例数
    for(const auto& s:invalid){check(!load(header+s,"from,to\n"),"malformed task accepted");check(!error.empty()&&g.vertexCount()==1&&g.task(0).id=="keep","failed load corrupted graph");++rejected;}
    for(const auto* s:{"from,to\nA,B\n","from,to\nA,A\nA,A\n","\"from,to\"\n","from,to\nA\n"}){check(!load(header+"A,x,1,1\n",s),"malformed dependency accepted");check(g.task(0).id=="keep","dependency failure corrupted graph");++rejected;}
    std::string tasks="\xEF\xBB\xBF" "id,name,duration,priority\r\n",deps="\xEF\xBB\xBF" "from,to\r\n";const int n=300;  // 带 BOM 与 CRLF 的合法数据
    for(int i=0;i<n;++i){tasks+="\"T,"+std::to_string(i)+"\",\"中文 😀 \"\"引号\"\"\","+std::to_string(1+i%20)+","+std::to_string(1+i%10)+"\r\n";if(i)deps+="\"T,"+std::to_string(i-1)+"\",\"T,"+std::to_string(i)+"\"\r\n";}
    check(load(tasks,deps)&&g.vertexCount()==n&&g.edgeCount()==n-1,"valid UTF8 CRLF load");std::ostringstream a,b;check(writeGraphCsv(a,b,g),"roundtrip write");TaskGraph copy;std::istringstream x(a.str()),y(b.str());check(loadTasks(x,y,copy,error)&&copy.vertexCount()==n&&copy.edgeCount()==n-1,"roundtrip read");for(int i=0;i<n;++i)check(copy.task(i).id==g.task(i).id&&copy.task(i).name==g.task(i).name&&copy.task(i).duration==g.task(i).duration&&copy.task(i).priority==g.task(i).priority&&copy.inDegree(i)==g.inDegree(i),"roundtrip mismatch");
    check(load(header+"A,无末尾换行,1,1","from,to"),"no final newline");  // 无末尾换行应可接受
    std::cout<<rejected<<" malformed cases rejected; 300 UTF-8 quoted tasks round-tripped; no-final-newline accepted\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
