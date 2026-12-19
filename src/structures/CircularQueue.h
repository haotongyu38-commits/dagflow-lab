#pragma once
#include <memory>
#include <stdexcept>
namespace dagflow {
class CircularQueue {
    std::unique_ptr<int[]> data_;
    int capacity_, head_=0, tail_=0, size_=0;  // 队头/队尾下标与元素数
public:
    explicit CircularQueue(int capacity): capacity_(capacity) {
        if (capacity<0) throw std::invalid_argument("negative capacity");  // 容量为负直接拒绝
        data_=std::make_unique<int[]>(capacity);  // 定长数组即环形缓冲
    }
    bool empty() const noexcept { return size_==0; }
    int size() const noexcept { return size_; }
    bool enqueue(int v) noexcept {
        if(size_==capacity_) return false;  // 队满拒绝入队
        data_[tail_]=v; if(++tail_==capacity_) tail_=0; ++size_; return true;  // 队尾写到头则回绕
    }
    bool dequeue(int& v) noexcept {
        if(empty()) return false;  // 队空无元素可出
        v=data_[head_]; if(++head_==capacity_) head_=0; --size_; return true;  // 队头移出后回绕
    }
};
}
