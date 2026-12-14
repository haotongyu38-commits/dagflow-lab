#pragma once
#include <memory>
#include <stdexcept>
namespace dagflow {
class CircularQueue {
    std::unique_ptr<int[]> data_;
    int capacity_, head_=0, tail_=0, size_=0;
public:
    explicit CircularQueue(int capacity): capacity_(capacity) {
        if (capacity<0) throw std::invalid_argument("negative capacity");
        data_=std::make_unique<int[]>(capacity);
    }
    bool empty() const noexcept { return size_==0; }
    int size() const noexcept { return size_; }
    bool enqueue(int v) noexcept {
        if(size_==capacity_) return false;
        data_[tail_]=v; if(++tail_==capacity_) tail_=0; ++size_; return true;
    }
    bool dequeue(int& v) noexcept {
        if(empty()) return false;
        v=data_[head_]; if(++head_==capacity_) head_=0; --size_; return true;
    }
};
}
