#pragma once
#include <string>

namespace dagflow {
// 严格 UTF-8 校验：拒绝内嵌 NUL、过长编码、代理项与超过 U+10FFFF 的码点
bool validUtf8(const std::string& s);
// 任务文本校验：非空白、不含换行，且是合法 UTF-8
bool validTaskText(const std::string& s);
}
