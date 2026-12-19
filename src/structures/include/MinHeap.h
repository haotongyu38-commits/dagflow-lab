#pragma once
#include "ReadyOrder.h"
namespace dagflow {
// 自实现小顶堆：数组存完全二叉树，下标 0 永远是最该先做的任务
class MinHeap {
    const TaskGraph& g_;
    ReadyOrder order_;
    std::unique_ptr<int[]> a_;  // 堆数组，按层码放二叉树
    int n_=0;  // 当前堆内元素数
    bool better(int a,int b) const { return order_.better(g_,a,b); }
public:
    explicit MinHeap(const TaskGraph& g,ReadyOrder order={});  // 容量等于顶点数
    int size() const noexcept {return n_;}
    void push(int v);  // 插入：新元素上浮
    int pop();         // 取出堆顶：末尾元素下沉
};
}
