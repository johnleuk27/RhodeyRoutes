#ifndef RHODEYROUTES_MIN_HEAP_H
#define RHODEYROUTES_MIN_HEAP_H

#include <cassert>
#include <cstddef>
#include <utility>
#include <vector>

namespace rr {

// Hand-written binary min-heap of (node, priority). Smallest priority comes
// out first. Same interface as StdHeap, so either can drive Dijkstra and A*.
//
// There is no decrease-key. When a search finds a shorter route to a node it
// pushes a second entry for that node, and the caller skips the stale entry
// when it pops (lazy deletion), exactly as it must with StdHeap.
//
// Ties break on the lower node index, because entries are compared as
// (priority, node) pairs with <. StdHeap orders its entries the same way, so
// the two heaps pop in an identical order and settle counts line up.
class BinaryHeap {
public:
    void push(int node, double priority) {
        data_.emplace_back(priority, node);  // new entry goes at the end...
        sift_up(data_.size() - 1);           // ...then rises to its place
    }

    // Smallest priority, as (node, priority). Undefined if the heap is empty.
    std::pair<int, double> pop() {
        assert(!data_.empty() && "pop() on an empty heap");

        const Entry top = data_.front();

        // Move the last entry into the root's slot and let it sink. This
        // keeps the array packed with no gaps.
        data_.front() = data_.back();
        data_.pop_back();
        if (!data_.empty()) sift_down(0);

        return {top.second, top.first};
    }

    bool empty() const { return data_.empty(); }

    std::size_t size() const { return data_.size(); }

private:
    using Entry = std::pair<double, int>;  // (priority, node), ordered on priority

    // Array layout: the children of index i are 2i+1 and 2i+2, and its parent
    // is (i-1)/2. Invariant: no entry is smaller than its parent.
    static std::size_t parent_of(std::size_t i) { return (i - 1) / 2; }
    static std::size_t left_of(std::size_t i) { return 2 * i + 1; }

    // Swap data_[i] with its parent while it is smaller than that parent.
    void sift_up(std::size_t i) {
        while (i > 0) {
            const std::size_t parent = parent_of(i);
            if (!(data_[i] < data_[parent])) break;  // already in place
            std::swap(data_[i], data_[parent]);
            i = parent;
        }
    }

    // Swap data_[i] with its smaller child while that child is smaller.
    void sift_down(std::size_t i) {
        const std::size_t n = data_.size();
        while (true) {
            const std::size_t left = left_of(i);
            const std::size_t right = left + 1;
            std::size_t smallest = i;

            if (left < n && data_[left] < data_[smallest]) smallest = left;
            if (right < n && data_[right] < data_[smallest]) smallest = right;
            if (smallest == i) break;  // both children are larger: in place

            std::swap(data_[i], data_[smallest]);
            i = smallest;
        }
    }

    std::vector<Entry> data_;  // data_[0] is the minimum
};

}  // namespace rr

#endif  // RHODEYROUTES_MIN_HEAP_H