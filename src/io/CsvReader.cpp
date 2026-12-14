#include "CsvReader.h"
#include "model/TextValidation.h"
#include <utility>

namespace dagflow {
bool readCsv(std::istream& input, std::vector<CsvRow>& rows, std::string& error) {
    std::vector<CsvRow> parsed;
    std::string line;
    std::size_t number = 0;
    error.clear();
    while (std::getline(input, line)) {
        ++number;
        if (!line.empty() && line.back() == '\r' && !input.eof()) line.pop_back();
        if(line.find('\r')!=std::string::npos || !validUtf8(line)) {
            error="line "+std::to_string(number)+": invalid UTF-8, NUL or bare carriage return";return false;
        }
        if (number == 1 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3);
        CsvRow row{number, {}};
        std::string field;
        enum class State { Start, Plain, Quoted, Closed };
        State state = State::Start;
        const auto fail = [&](const char* why) {
            error = "line " + std::to_string(number) + ": " + why;
            return false;
        };
        for (char ch : line) {
            if (state == State::Quoted) {
                if (ch == '"') state = State::Closed;
                else field += ch;
            } else if (state == State::Closed && ch == '"') {
                field += '"'; state = State::Quoted;
            } else if (ch == ',') {
                row.fields.push_back(std::move(field)); field.clear(); state = State::Start;
            } else if (state == State::Closed) {
                return fail("unexpected character after closing quote");
            } else if (ch == '"') {
                if (state != State::Start) return fail("unexpected quote in unquoted field");
                state = State::Quoted;
            } else {
                field += ch; state = State::Plain;
            }
        }
        if (state == State::Quoted) return fail("unterminated quoted field");
        row.fields.push_back(std::move(field));
        parsed.push_back(std::move(row));
    }
    if (input.bad() || (!input.eof() && input.fail())) { error = "input read failure"; return false; }
    if (parsed.empty()) { error = "empty CSV"; return false; }
    rows.swap(parsed);
    return true;
}
}
