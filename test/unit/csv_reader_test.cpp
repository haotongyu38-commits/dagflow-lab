#include "io/CsvReader.h"
#include <iostream>
#include <sstream>

int main() {
    using dagflow::CsvRow;
    using dagflow::readCsv;
    std::vector<CsvRow> rows;
    std::string error;
    auto check = [](bool condition, const char* name) {
        if (!condition) std::cerr << "FAIL: " << name << '\n';
        return condition;
    };
    std::istringstream good("\xEF\xBB\xBF" "id,name,duration,priority\r\nJ01,\"a,b\"\"c\",5,1\r\nJ02,,3,2\n");
    if (!check(readCsv(good, rows, error), "valid CSV")) return 1;
    if (!check(rows.size() == 3 && rows[0].fields[0] == "id" && rows[1].line == 2 && rows[1].fields[1] == "a,b\"c" && rows[2].fields[1].empty(), "BOM/CRLF/quoted comma/escaped quote/empty field")) return 1;
    for (const char* bad : {"", "id,name\nJ01,\"bad", "id,name\nJ01,a\"b", "id,name\nJ01,\"a\"b"}) {
        std::istringstream in(bad);
        if (!check(!readCsv(in, rows, error) && !error.empty() && rows.size() == 3 && rows[1].fields[1] == "a,b\"c", "invalid input preserves previous rows")) return 1;
    }
    std::istringstream header("from,to\n");
    if (!check(readCsv(header, rows, error) && rows.size() == 1, "header-only deps")) return 1;
    std::cout << "CSV helper checks passed\n";
}
