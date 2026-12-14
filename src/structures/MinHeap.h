#pragma once
#include "TaskGraph.h"
namespace dagflow {
class MinHeap {
    const TaskGraph& g_;
    std::unique_ptr<int[]> a_;
    int n_=0;
    bool better(int a,int b) const {
        const int p=g_.task(a).priority,q=g_.task(b).priority;
        return p<q || (p==q && a<b);
    }
public:
    explicit MinHeap(const TaskGraph& g):g_(g),a_(std::make_unique<int[]>(g.vertexCount())) {}
    int size() const noexcept {return n_;}
    void push(int v) {
        if(n_==g_.vertexCount()) throw std::logic_error("heap full");
        int i=n_++;
        while(i>0 && better(v,a_[(i-1)/2])) {a_[i]=a_[(i-1)/2];i=(i-1)/2;}
        a_[i]=v;
    }
    int pop() {
        if(!n_) throw std::logic_error("heap empty");
        const int best=a_[0],v=a_[--n_];
        if(!n_) return best;
        int i=0;
        while(i<n_/2) {
            int c=2*i+1;
            if(c+1<n_ && better(a_[c+1],a_[c])) ++c;
            if(!better(a_[c],v)) break;
            a_[i]=a_[c];i=c;
        }
        a_[i]=v;return best;
    }
};
}
