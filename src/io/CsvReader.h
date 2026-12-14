#pragma once
#include <cstddef>
#include <istream>
#include <string>
#include <vector>

namespace dagflow {
// CSV helper only; does not implement task graph or semantic validation.
struct CsvRow {
    std::size_t line = 0;
    std::vector<std::string> fields;
};
// Supports UTF-8 BOM, LF/CRLF, quoted commas and escaped quotes.
// Embedded newlines in quoted fields are intentionally unsupported.
bool readCsv(std::istream& input, std::vector<CsvRow>& rows, std::string& error);
}
