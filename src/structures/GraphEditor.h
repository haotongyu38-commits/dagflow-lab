#pragma once
#include "TaskGraph.h"
namespace dagflow
{
    enum class EditKind
    {
        Add,
        Remove,
        Replace
    };
    // 增删改一个任务：先建新图，成功后才 g.swap(next) 整体替换，失败保留旧图
    bool editTask(TaskGraph &g, EditKind kind, const std::string &id, const Task &value, std::string &error);
    // 增删改一条依赖：语义同上，失败时旧图一动不动
    bool editDependency(TaskGraph &g, EditKind kind, const std::string &from, const std::string &to, const std::string &newFrom, const std::string &newTo, std::string &error);
}
