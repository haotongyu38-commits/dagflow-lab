#include "GraphEditor.h"
#include <limits>
namespace dagflow
{
    bool editTask(TaskGraph &g, EditKind kind, const std::string &id, const Task &value, std::string &error)
    {
        error.clear();
        auto fail = [&](const char *s)
        {error=s;return false; };                                                                    // 记录错误原因并返回失败
        const int n = g.vertexCount(), e = g.edgeCount(), old = g.findTask(id); // old 是原任务下标
        if (kind != EditKind::Add && old < 0)
            return fail("Unknown task");
        if (kind == EditKind::Remove && n == 1)
            return fail("Cannot remove the last task");
        if (kind == EditKind::Add && n == std::numeric_limits<int>::max())
            return fail("Too many tasks");
        const int size = n + (kind == EditKind::Add ? 1 : kind == EditKind::Remove ? -1
                                                                                   : 0); // 新图顶点数
        TaskGraph next(size, e);
        auto map = std::make_unique<int[]>(n); // map 记旧下标到新下标
        auto validText = [](const std::string &s)
        { return s.find_first_not_of(" \t\r\n") != std::string::npos && s.find_first_of("\r\n") == std::string::npos; };
        if (kind != EditKind::Remove && (!validText(value.id) || !validText(value.name)))
            return fail("Invalid task text");
        for (int i = 0; i < n; ++i)
        {
            if (kind == EditKind::Remove && i == old)
            {
                map[i] = -1;
                continue;
            } // 被删任务不留新下标
            map[i] = next.vertexCount();
            if (!next.addTask(kind == EditKind::Replace && i == old ? value : g.task(i)))
                return fail("Duplicate ID or invalid task values");
        }
        if (kind == EditKind::Add && !next.addTask(value))
            return fail("Duplicate ID or invalid task values");
        for (int u = 0; u < n; ++u)
            if (map[u] >= 0)
            {
                // 旧后继是按头插法倒着串的，先倒序取出再回插，才能保持原来的遍历顺序
                int degree = 0;
                for (int j = g.firstEdge(u); j != -1; j = g.nextEdge(j))
                    ++degree; // 先数出边条数
                auto targets = std::make_unique<int[]>(degree);
                int k = 0;
                for (int j = g.firstEdge(u); j != -1; j = g.nextEdge(j))
                    targets[k++] = g.edgeTo(j); // 顺序记下旧后继
                while (k)
                {
                    int v = map[targets[--k]];
                    if (v >= 0 && !next.addDependency(map[u], v))
                        return fail("Rebuild failed");
                } // 倒序回插保序
            }
        g.swap(next);
        return true; // 成功才用新图替换旧图
    }
    bool editDependency(TaskGraph &g, EditKind kind, const std::string &from, const std::string &to, const std::string &newFrom, const std::string &newTo, std::string &error)
    {
        error.clear();
        auto fail = [&](const char *s)
        {error=s;return false; }; // 记录错误原因并返回失败
        const int n = g.vertexCount(), e = g.edgeCount();
        int u = -1, v = -1, a = -1, b = -1;
        if (kind != EditKind::Add)
        {
            u = g.findTask(from);
            v = g.findTask(to);
            if (u < 0 || v < 0)
                return fail("Unknown task");
        } // 改删先定位旧边
        if (kind != EditKind::Remove)
        {
            a = g.findTask(newFrom);
            b = g.findTask(newTo);
            if (a < 0 || b < 0)
                return fail("Unknown task");
        } // 增改先定位新边
        if (kind == EditKind::Add && e == std::numeric_limits<int>::max())
            return fail("Too many dependencies");
        if (kind != EditKind::Add)
        {
            bool found = false;
            for (int j = g.firstEdge(u); j != -1; j = g.nextEdge(j))
                if (g.edgeTo(j) == v)
                    found = true;
            if (!found)
                return fail("Unknown dependency");
        }
        TaskGraph next(n, e + (kind == EditKind::Add ? 1 : kind == EditKind::Remove ? -1
                                                                                    : 0)); // 新图边数随增删调整
        for (int i = 0; i < n; ++i)
            if (!next.addTask(g.task(i)))
                return fail("Rebuild failed"); // 原样复制全部任务
        for (int i = 0; i < n; ++i)
        {
            int degree = 0;
            for (int j = g.firstEdge(i); j != -1; j = g.nextEdge(j))
                ++degree; // 先数出边条数
            auto targets = std::make_unique<int[]>(degree);
            int k = 0;
            for (int j = g.firstEdge(i); j != -1; j = g.nextEdge(j))
                targets[k++] = g.edgeTo(j); // 顺序记下旧后继
            while (k)
            {
                int t = targets[--k];
                if (i == u && t == v)
                    continue;
                if (!next.addDependency(i, t))
                    return fail("Rebuild failed");
            }
        }
        if (kind != EditKind::Remove && !next.addDependency(a, b))
            return fail("Duplicate dependency"); // 非删除则加回新边
        g.swap(next);
        return true; // 成功才用新图替换旧图
    }
}
