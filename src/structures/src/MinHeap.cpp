#include "MinHeap.h"
#include <stdexcept>
namespace dagflow
{
    MinHeap::MinHeap(const TaskGraph &g, ReadyOrder order) : g_(g), order_(order), a_(std::make_unique<int[]>(g.vertexCount())) {}
    void MinHeap::push(int v)
    {
        if (n_ == g_.vertexCount())
            throw std::logic_error("heap full"); // 容量等于顶点数
        int i = n_++;                            // i 是新元素落点
        while (i > 0 && better(v, a_[(i - 1) / 2]))
        {
            a_[i] = a_[(i - 1) / 2];
            i = (i - 1) / 2;
        }          // 上浮：父节点下拉填空位
        a_[i] = v; // 落到最终位置
    }
    int MinHeap::pop()
    {
        if (!n_)
            throw std::logic_error("heap empty"); // 空堆不能取
        const int best = a_[0], v = a_[--n_];     // 堆顶最优，末尾顶上
        if (!n_)
            return best; // 只剩一个直接返回
        int i = 0;
        while (i < n_ / 2)
        {                      // i<n_/2 即还有孩子
            int c = 2 * i + 1; // 左孩子下标
            if (c + 1 < n_ && better(a_[c + 1], a_[c]))
                ++c; // 取更优的孩子
            if (!better(a_[c], v))
                break; // 孩子不如 v 就停
            a_[i] = a_[c];
            i = c; // 下沉：孩子上移填空位
        }
        a_[i] = v;
        return best; // 落位并返回最值
    }
}
