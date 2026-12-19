#pragma once
#include <cstddef>
#include <istream>
#include <string>
#include <vector>

namespace dagflow {
// CSV helper only; does not implement task graph or semantic validation.
struct CsvRow {  // 一行 CSV 记录
    std::size_t line = 0;  // 原文件行号，报错用
    std::vector<std::string> fields;  // 按逗号切出的字段
};
// Supports UTF-8 BOM, LF/CRLF, quoted commas and escaped quotes.
// Embedded newlines in quoted fields are intentionally unsupported.
bool readCsv(std::istream& input, std::vector<CsvRow>& rows, std::string& error);  // 失败时 rows 保持原样
}
