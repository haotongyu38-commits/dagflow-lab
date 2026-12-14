#pragma once
#include "ReadyOrder.h"
namespace dagflow {
// Worst-ranked at the front; best-ranked at the back.
class OrderedList {
    const TaskGraph& g_;
    ReadyOrder order_;
    std::unique_ptr<int[]> items_;
    int size_=0;
    bool better(int a,int b) const { return order_.better(g_,a,b); }
public:
    explicit OrderedList(const TaskGraph& g,ReadyOrder order={}):g_(g),order_(order),items_(std::make_unique<int[]>(g.vertexCount())) {}
    int size() const noexcept { return size_; }
    void push(int v) {
        if(size_==g_.vertexCount()) throw std::logic_error("ready list full");
        int i=size_;
        while(i>0 && better(items_[i-1],v)) { items_[i]=items_[i-1]; --i; }
        items_[i]=v; ++size_;
    }
    int pop() {
        if(!size_) throw std::logic_error("ready list empty");
        return items_[--size_];
    }
};
}
