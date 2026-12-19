#include "OrderedList.h"
#include <stdexcept>
namespace dagflow
{
    OrderedList::OrderedList(const TaskGraph &g, ReadyOrder order) : g_(g), order_(order), items_(std::make_unique<int[]>(g.vertexCount())) {}
    void OrderedList::push(int v)
    {
        if (size_ == g_.vertexCount())  // 表满则拒绝插入
            throw std::logic_error("ready list full");
        int i = size_;  // 从尾部空位开始挪
        while (i > 0 && better(items_[i - 1], v))  // 前一个更优就让位
        {
            items_[i] = items_[i - 1];  // 更优元素右移一格
            --i;
        }
        items_[i] = v;  // 空位填入新元素
        ++size_;
    }
    int OrderedList::pop()
    {
        if (!size_)  // 空表不能取
            throw std::logic_error("ready list empty");
        return items_[--size_];  // 最右最优，O(1) 取出
    }
}
