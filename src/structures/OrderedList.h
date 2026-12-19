#pragma once
#include "ReadyOrder.h"
namespace dagflow
{
    // 有序线性表：最左最差、最右最优，取出最优是 O(1)
    class OrderedList
    {
        const TaskGraph &g_;
        ReadyOrder order_;
        std::unique_ptr<int[]> items_;  // 定长数组，最右最优
        int size_ = 0;
        bool better(int a, int b) const { return order_.better(g_, a, b); }

    public:
        explicit OrderedList(const TaskGraph &g, ReadyOrder order = {});  // 容量等于顶点数
        int size() const noexcept { return size_; }
        void push(int v);  // 插入：把更优的元素往右挪，空出的位置放新元素
        int pop();         // 取出并删除最优元素
    };
}
