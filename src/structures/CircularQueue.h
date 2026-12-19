#pragma once
#include <memory>

namespace dagflow {
// 自实现循环队列（M2 要求，Kahn 拓扑排序用它存零入度顶点）
class CircularQueue {
    std::unique_ptr<int[]> data_;  // 定长数组即环形缓冲
    int capacity_, head_=0, tail_=0, size_=0;  // 队头/队尾下标与元素数
public:
    explicit CircularQueue(int capacity);  // 容量为负直接抛异常
    bool empty() const noexcept { return size_==0; }
    int size() const noexcept { return size_; }
    bool enqueue(int v) noexcept;  // 队满返回 false
    bool dequeue(int& v) noexcept;  // 队空返回 false
};
}
