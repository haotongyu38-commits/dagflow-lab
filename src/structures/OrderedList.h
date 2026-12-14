#pragma once
#include "TaskGraph.h"
namespace dagflow {
// Worst-ranked at the front; best-ranked at the back.
class OrderedList {
    const TaskGraph& g_;
    std::unique_ptr<int[]> items_;
    int size_=0;
    bool better(int a,int b) const {
        int p=g_.task(a).priority,q=g_.task(b).priority;
        return p<q || (p==q && a<b);
    }
public:
    explicit OrderedList(const TaskGraph& g):g_(g),items_(std::make_unique<int[]>(g.vertexCount())) {}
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
