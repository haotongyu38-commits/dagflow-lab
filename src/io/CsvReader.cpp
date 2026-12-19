#include "CsvReader.h"
#include "model/TextValidation.h"
#include <utility>

namespace dagflow {
bool readCsv(std::istream& input, std::vector<CsvRow>& rows, std::string& error) {
    std::vector<CsvRow> parsed;  // 先攒局部变量，成功才换入
    std::string line;
    std::size_t number = 0;
    error.clear();
    while (std::getline(input, line)) {
        ++number;
        if (!line.empty() && line.back() == '\r' && !input.eof()) line.pop_back();  // 去掉 CRLF 的回车符
        if(line.find('\r')!=std::string::npos || !validUtf8(line)) {  // 整行校验：裸回车或非法 UTF-8
            error="line "+std::to_string(number)+": invalid UTF-8, NUL or bare carriage return";return false;
        }
        if (number == 1 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3);  // 首行去掉 UTF-8 BOM
        CsvRow row{number, {}};
        std::string field;
        enum class State { Start, Plain, Quoted, Closed };  // 四个状态
        State state = State::Start;  // 从 Start 开始
        const auto fail = [&](const char* why) {
            error = "line " + std::to_string(number) + ": " + why;
            return false;
        };
        for (char ch : line) {
            if (state == State::Quoted) {
                if (ch == '"') state = State::Closed;  // 闭合引号
                else field += ch;
            } else if (state == State::Closed && ch == '"') {  // "" 表示一个引号
                field += '"'; state = State::Quoted;
            } else if (ch == ',') {
                row.fields.push_back(std::move(field)); field.clear(); state = State::Start;  // 逗号结束一个字段
            } else if (state == State::Closed) {
                return fail("unexpected character after closing quote");
            } else if (ch == '"') {
                if (state != State::Start) return fail("unexpected quote in unquoted field");  // 非起始处冒出引号
                state = State::Quoted;
            } else {
                field += ch; state = State::Plain;  // 普通字符
            }
        }
        if (state == State::Quoted) return fail("unterminated quoted field");  // 引号没有闭合
        row.fields.push_back(std::move(field));  // 收下最后一个字段
        parsed.push_back(std::move(row));
    }
    if (input.bad() || (!input.eof() && input.fail())) { error = "input read failure"; return false; }  // 读流出错
    if (parsed.empty()) { error = "empty CSV"; return false; }  // 连表头都没有也算失败
    rows.swap(parsed);  // 成功才写回 rows
    return true;
}
}
