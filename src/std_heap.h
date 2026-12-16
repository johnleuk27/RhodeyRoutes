#ifndef RHODEYROUTES_STD_HEAP_H
#define RHODEYROUTES_STD_HEAP_H

#include <cstddef>
#include <functional>
#include <queue>
#include <utility>
#include <vector>

namespace rr {

// Min-heap wrapper over std::priority_queue, which is a max-heap by default.
// Stand-in for the hand-written binary heap while the algorithms are being
// written, and the baseline it gets benchmarked against.
class StdHeap {
    using Entry = std::pair<double, int>;  // (priority, node), ordered on priority

public:
    void push(int node, double priority) { heap_.emplace(priority, node); }

    // Smallest priority, as (node, priority). Undefined if the heap is empty.
    std::pair<int, double> pop() {
        const Entry top = heap_.top();
        heap_.pop();
        return {top.second, top.first};
    }

    bool empty() const { return heap_.empty(); }

    std::size_t size() const { return heap_.size(); }

private:
    // std::greater flips the max-heap into a min-heap. Equal priorities break
    // on the smaller node index, so a run is reproducible; the hand-written
    // heap has to break ties the same way for settle counts to line up.
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> heap_;
};

}  // namespace rr

#endif  // RHODEYROUTES_STD_HEAP_H
