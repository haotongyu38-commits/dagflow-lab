#pragma once
#include <cstddef>
#include <istream>
#include <string>
#include <vector>

namespace dagflow {
// 只做 CSV 文本切分，不建图、不做业务校验
struct CsvRow {  // 一行 CSV 记录
    std::size_t line = 0;  // 原文件行号，报错用
    std::vector<std::string> fields;  // 按逗号切出的字段
};
// 支持 UTF-8 BOM、LF/CRLF、引号包裹的逗号与转义引号
// 引号字段里嵌换行是故意不支持的
bool readCsv(std::istream& input, std::vector<CsvRow>& rows, std::string& error);  // 失败时 rows 保持原样
}
