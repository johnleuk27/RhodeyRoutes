#ifndef RHODEYROUTES_MIN_HEAP_H
#define RHODEYROUTES_MIN_HEAP_H

#include <cstddef>
#include <utility>
#include <vector>

namespace rr {

// Min-heap of (node, priority). Smallest priority comes out first.
// Ties break on lower node index (compare pairs with <), matching StdHeap.
class BinaryHeap {
public:
    void push(int node, double priority);   // add, then sift up
    std::pair<int, double> pop();           // remove + return min, then sift down
    bool empty() const;
    std::size_t size() const;

private:
    std::vector<std::pair<double, int>> data_;  // (priority, node); data_[0] is the min
};

}  // namespace rr

#endif  // RHODEYROUTES_MIN_HEAP_H