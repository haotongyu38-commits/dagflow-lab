#include "io/CsvReader.h"
#include <iostream>
#include <sstream>

int main() {
    using dagflow::CsvRow;
    using dagflow::readCsv;
    std::vector<CsvRow> rows;  // 复用同一个输出容器
    std::string error;
    auto check = [](bool condition, const char* name) {
        if (!condition) std::cerr << "FAIL: " << name << '\n';  // 失败就打印哪项
        return condition;
    };
    std::istringstream good("\xEF\xBB\xBF" "id,name,duration,priority\r\nJ01,\"a,b\"\"c\",5,1\r\nJ02,,3,2\n");  // 好输入：BOM、CRLF、引号
    if (!check(readCsv(good, rows, error), "valid CSV")) return 1;  // 合法输入应成功
    if (!check(rows.size() == 3 && rows[0].fields[0] == "id" && rows[1].line == 2 && rows[1].fields[1] == "a,b\"c" && rows[2].fields[1].empty(), "BOM/CRLF/quoted comma/escaped quote/empty field")) return 1;
    for (const char* bad : {"", "id,name\nJ01,\"bad", "id,name\nJ01,a\"b", "id,name\nJ01,\"a\"b"}) {  // 四种坏输入都要报错
        std::istringstream in(bad);  // 逐个重新解析
        if (!check(!readCsv(in, rows, error) && !error.empty() && rows.size() == 3 && rows[1].fields[1] == "a,b\"c", "invalid input preserves previous rows")) return 1;
    }
    std::istringstream header("from,to\n");  // 只有表头的文件
    if (!check(readCsv(header, rows, error) && rows.size() == 1, "header-only deps")) return 1;  // 应解析出一行
    std::cout << "CSV helper checks passed\n";
}
