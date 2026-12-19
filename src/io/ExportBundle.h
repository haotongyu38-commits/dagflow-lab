#pragma once
#include "services/PolicyReview.h"
#include <filesystem>
#include <iosfwd>
#include <string>

namespace dagflow {
// 按 CSV 规则写一个字段：两端加引号，内部引号翻倍
void writeCsvField(std::ostream& out,const std::string& value);
// 把任务图写成 tasks.csv 与 deps.csv 两份内容
bool writeGraphCsv(std::ostream& tasks,std::ostream& deps,const TaskGraph& g);
// 导出一整个结果包（图 + 调度 + 指标 + 关键路径 + 策略对比）；m 为 0 时只导图
bool exportBundle(const std::filesystem::path& folder,const TaskGraph& g,int m,Policy policy,std::string& error);
}
